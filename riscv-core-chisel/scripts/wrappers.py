#!/usr/bin/env python3
"""Generate wiring-only legacy tops from the elaborated Chisel port declarations."""
from pathlib import Path
import re
import sys


def ports(source, module):
    header = re.search(rf'\bmodule {module}\s*\((.*?)\);', source, re.S).group(1)
    result = []
    direction, width = None, ''
    for item in header.split(','):
        item = item.strip()
        match = re.fullmatch(r'(input|output)\s+(\[\d+:\d+\])?\s*(\w+)', item)
        if match:
            direction, width, name = match.groups()
            width = width or ''
        else:
            name = item
            if not re.fullmatch(r'\w+', name):
                raise ValueError(f'Unexpected port declaration: {item}')
        result.append((direction, width, name))
    return result


def declaration(direction, width, name, public=False):
    annotation = ' /* verilator public_flat_rd */' if public else ''
    return f'{direction} {width} {name}{annotation}'


def observed_instance(module, connections):
    ordinary = [(name, target) for name, target in connections
                if not name.startswith(('io_retire_', 'io_performance_', 'io_icache_'))]
    observed = [(name, target) for name, target in connections if (name, target) not in ordinary]
    text = module + ' u_chisel (\n' + ',\n'.join(f' .{name}({target})' for name, target in ordinary)
    text += '\n`ifndef SYNTHESIS\n'
    text += ''.join(f' , .{name}({target})\n' for name, target in observed)
    text += '`else\n' + ''.join(f' , .{name}()\n' for name, _ in observed)
    return text + '`endif\n);\n'


def debug_name(name, soc):
    if name.startswith('io_retire_'):
        suffix = name.removeprefix('io_retire_')
        return 'core_retire_valid' if soc and suffix == 'valid' else 'debug_retire_' + suffix
    if name.startswith('io_performance_'):
        suffix = name.removeprefix('io_performance_')
        suffix = re.sub(r'_(\d+)$', r'[\1]', suffix)
        return ('debug_perf_' if soc else 'performance_') + suffix
    if name.startswith('io_icache_'):
        suffix = name.removeprefix('io_icache_')
        suffix = re.sub(r'(?<!^)(?=[A-Z])', '_', suffix).lower()
        return 'debug_perf_icache_' + suffix
    return None


def debug_declarations(port_list, soc):
    result = []
    seen = set()
    for _, width, name in port_list:
        target = debug_name(name, soc)
        if target is None:
            continue
        target = re.sub(r'\[\d+\]$', '', target)
        if target in seen:
            continue
        seen.add(target)
        dimensions = '[7]' if 'class_' in target else ''
        result.append(declaration('logic' if soc else 'output logic', width, target + dimensions, soc))
    return result


def sim(port_list):
    debug = debug_declarations(port_list, False)
    header = '''module riscv_core_sim #(
  parameter int unsigned ImemResponseLatency = 1,
  parameter int unsigned ImemMaxOutstanding = 1,
  parameter int unsigned DmemResponseLatency = 1,
  parameter int unsigned DmemMaxOutstanding = 1
)(input logic clk_i, input logic rst_ni, input logic [31:0] boot_pc_i
`ifndef SYNTHESIS
,
'''
    header += ',\n'.join(debug) + '\n`endif\n);\n'
    wires, connections = [], []
    for _, width, name in port_list:
        target = debug_name(name, False)
        if name in ('clock', 'reset', 'io_bootPc'):
            target = {'clock': 'clk_i', 'reset': '~rst_ni', 'io_bootPc': 'boot_pc_i'}[name]
        if target is None:
            target = name
            wires.append(declaration('logic', width, name) + ';')
        connections.append((name, target))
    text = header + '\n'.join(wires) + '\n' + observed_instance('RiscvCore', connections)
    for bus, cap in [('imem', 'Imem'), ('dmem', 'Dmem')]:
        mapping = {'clk_i': 'clk_i', 'rst_ni': 'rst_ni', 'flush_i': 'io_flush' if bus == 'imem' else "1'b0"}
        mapping.update((name.removeprefix(f'io_{bus}_'), name) for _, _, name in port_list if name.startswith(f'io_{bus}_'))
        mapping.setdefault('req_bits_write', "1'b0")
        mapping.setdefault('req_bits_size', "2'd2")
        mapping.setdefault('req_bits_wdata', "32'd0")
        text += f'chisel_mem_sim #(.IsDmem({int(bus == "dmem")}), .ResponseLatency({cap}ResponseLatency), .MaxOutstanding({cap}MaxOutstanding)) u_{bus} (\n'
        text += ',\n'.join(f' .{a}({b})' for a, b in mapping.items()) + '\n);\n'
    return text + 'endmodule\n'


def soc(port_list):
    axi = [(direction, width, name) for direction, width, name in port_list if name.startswith('io_axi_')]
    def axi_name(name, slave=False):
        name = name.removeprefix('io_axi_').replace('_bits_', '').replace('_', '')
        return ('io_slave_' if slave else 'io_master_') + name
    top_ports = ['input clock', 'input reset', 'input io_interrupt']
    top_ports += [declaration(d, w, axi_name(n)) for d, w, n in axi]
    top_ports += [declaration('output' if d == 'input' else 'input', w, axi_name(n, True)) for d, w, n in axi]
    text = 'module ysyx_25080230(\n' + ',\n'.join(top_ports) + '\n);\n'
    text += '`ifndef SYNTHESIS\n' + ';\n'.join(debug_declarations(port_list, True)) + ';\n`endif\n'
    connections = []
    for _, _, name in port_list:
        target = name if name in ('clock', 'reset') else debug_name(name, True)
        if name.startswith('io_axi_'):
            target = axi_name(name)
        if target is None:
            raise ValueError(name)
        connections.append((name, target))
    text += observed_instance('RiscvSystem', connections)
    for d, _, n in axi:
        if d == 'input':
            text += f"assign {axi_name(n, True)} = '0;\n"
    return text + 'endmodule\n'



def core_abi(port_list):
    text = """module riscv_core_impl (
 input logic clk_i, rst_ni,
 input riscv_core_pkg::pc_t boot_pc_i,
 core_bus_if imem, dmem,
 output logic imem_flush_o, imem_invalidate_o
`ifndef SYNTHESIS
 , output logic debug_retire_valid_o,
 output riscv_debug_pkg::retire_debug_payload_t debug_retire_o,
 output riscv_debug_pkg::performance_debug_payload_t performance_o
`endif
);
"""
    targets = {}
    for _, _, name in port_list:
        if name in ('clock', 'reset', 'io_bootPc', 'io_flush', 'io_invalidate'):
            targets[name] = dict(clock='clk_i', reset='~rst_ni', io_bootPc='boot_pc_i',
                                 io_flush='imem_flush_o', io_invalidate='imem_invalidate_o')[name]
        elif name.startswith(('io_imem_', 'io_dmem_')):
            bus, field = name[3:].split('_', 1)
            if '_bits_' in field:
                channel, leaf = field.split('_bits_')
                field = channel + '_payload.' + leaf
            targets[name] = bus + '.' + field
    ordinary = ',\n'.join(f' .{name}({target})' for name, target in targets.items())
    text += 'RiscvCore u_chisel (\n' + ordinary + '\n`ifndef SYNTHESIS\n'
    for _, _, name in port_list:
        if name.startswith('io_retire_'):
            field = name.removeprefix('io_retire_')
            if field == 'valid': target = 'debug_retire_valid_o'
            elif field in ('pc','instr','instid'): target = 'debug_retire_o.meta.' + field
            elif field.startswith('redirect_'): target = 'debug_retire_o.redirect.' + field.removeprefix('redirect_').replace('target', 'target_pc')
            elif field.startswith('mem_'): target = 'debug_retire_o.mem.' + field
            elif field in ('mstatus','mtvec','mepc','mcause','mtval'): target = 'debug_retire_o.csr.' + field
            else: target = 'debug_retire_o.' + field
            text += f' , .{name}({target})\n'
        elif name.startswith('io_performance_'):
            field = name.removeprefix('io_performance_')
            match = re.fullmatch(r'class_(.*)_(\d+)', field)
            if match: target = f'performance_o.classes[{match[2]}].{match[1]}'
            elif field.startswith(('imem_', 'dmem_')):
                bus, field = field.split('_', 1)
                target = 'performance_o.' + bus + '.' + field
            else: target = 'performance_o.' + field
            text += f' , .{name}({target})\n'
    text += '`else\n'
    for _, _, name in port_list:
        if name.startswith(('io_retire_', 'io_performance_')):
            text += f' , .{name}()\n'
    return text + '`endif\n);\nendmodule\n'


if __name__ == '__main__':
    directory = Path(sys.argv[1]) / 'rtl'
    source = (directory / 'RiscvSystem.sv').read_text()
    preamble = '// Generated wiring only; CPU, cache and bus logic are implemented in Chisel.\n'
    (directory / 'riscv_core_sim.sv').write_text(preamble + sim(ports(source, 'RiscvCore')))
    (directory / 'ysyx_25080230.sv').write_text(preamble + soc(ports(source, 'RiscvSystem')))
    (directory / 'chisel_mem_sim.sv').write_text(Path('rtl/SimMemory.sv').read_text())

    (directory / 'CoreABI.sv').write_text(Path('rtl/CoreABI.sv').read_text())
    (directory / 'riscv_core_impl.sv').write_text(preamble + core_abi(ports(source, 'RiscvCore')))
