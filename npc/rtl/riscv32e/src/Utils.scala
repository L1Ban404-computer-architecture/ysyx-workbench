package rtl.riscv32e.Utils

import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._

// /* 独热码译码器 */

case class OutFormat(
  val num:   Int,
  val width: Int,
  val defaultSignal: Int) {}

case class DecodeEntry(
  val inPat:      BitPat,
  val outSignals: Seq[(Int, Int)]) // (信号编号, 独热码位置)

case class EntryPattern(
  val inPat:  BitPat,
  val outPat: BitPat)
    extends DecodePattern {
  def bitPat: BitPat = outPat
}

class DecoderEntryField(
  val w:           Int,
  val realDefault: BitPat)
    extends DecodeField[EntryPattern, UInt] {
  def name       = "DecoderEntry"
  def chiselType = UInt(w.W)
  // Default to invalid instruction, should only be used in testing
  override def default: BitPat = realDefault
  def genTable(instPat: EntryPattern): BitPat = instPat.inPat
}

case class Decoder1H(
  val outFormats:  Seq[OutFormat],
  val decodeTable: Seq[DecodeEntry],
  val realDefault: BitPat) {

  val entryPatterns: Seq[EntryPattern] = decodeTable.map { entry =>
    val sortedOutFormats: Seq[OutFormat] = outFormats.sortBy(_.num)
    val outBits      = (0 to outFormats.map(_.num).max).map { signalIdx =>
      val format = sortedOutFormats(signalIdx)
      entry.outSignals.find(_._1 == signalIdx) match {
        case Some((_, signal)) =>
          if (signal < format.width) BitPat((1 << signal).U(format.width.W))
          else BitPat("b" + "?" * format.width)
        case None              =>
          if (format.defaultSignal < format.width) BitPat((1 << format.defaultSignal).U(format.width.W))
          else BitPat("b" + "?" * format.width)
      }
    }
    val concatenated = outBits.reduceLeft((acc, pat) => BitPat(Cat(acc.value.U, pat.value.U)))
    EntryPattern(entry.inPat, concatenated)
  }

  val decoder = new DecodeTable(entryPatterns, Seq(new DecoderEntryField(outFormats.map(_.width).sum, realDefault)))
}
