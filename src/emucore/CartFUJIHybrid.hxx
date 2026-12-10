//============================================================================
//
//   SSSS    tt          lll  lll
//  SS  SS   tt           ll   ll
//  SS     tttttt  eeee   ll   ll   aaaa
//   SSSS    tt   ee  ee  ll   ll      aa
//      SS   tt   eeeeee  ll   ll   aaaaa  --  "An Atari 2600 VCS Emulator"
//  SS  SS   tt   ee      ll   ll  aa  aa
//   SSSS     ttt  eeeee llll llll  aaaaa
//
// Copyright (c) 1995-2026 by Bradford W. Mott, Stephen Anthony
// and the Stella Team
//
// See the file "License.txt" for information on usage and redistribution of
// this file, and for a DISCLAIMER OF ALL WARRANTIES.
//============================================================================

#ifndef CARTRIDGE_FUJI_HYBRID_HXX
#define CARTRIDGE_FUJI_HYBRID_HXX

#include "System.hxx"
#include "CartFUJI.hxx"

/**
  The board of a FujiNet hybrid (fuji_mailbox.h, FN_R_BOARD): Stella's own
  F6, F6SC, F4 or F4SC, whose last bank gives $1800-$1F1F to the mailbox.
  While that bank is selected its pages there read through peek(), and the
  mailbox half is the CartridgeFUJI's to serve; everything else, the
  hotspots and the Super Chip included, is the board's.

  @author  Thomas Cherryhomes
*/
template<class Board>
class CartridgeFUJIHybrid : public Board
{
  public:
    CartridgeFUJIHybrid(ByteSpan image, string_view md5, const Settings& settings,
                        CartridgeFUJI& fuji)
      : Board(image, md5, settings), myFuji{fuji} { }
    ~CartridgeFUJIHybrid() override = default;

    bool bank(uInt16 bank, uInt16 segment = 0) override
    {
      const bool changed = Board::bank(bank, segment);

      // The board installs its bank with direct reads; the mailbox half must
      // be read live, as the cartridge paints it
      if(fujiBank())
        for(uInt16 addr = MAILBOX; addr < PAGES_END; addr += System::PAGE_SIZE)
        {
          System::PageAccess access = this->mySystem->getPageAccess(addr);
          access.directPeekBase = nullptr;
          this->mySystem->setPageAccess(addr, access);
        }
      return changed;
    }

    uInt8 peek(uInt16 address) override
    {
      return isMailbox(address) ? myFuji.mailboxPeek(address, true)
                                : Board::peek(address);
    }

    uInt8 peekOob(uInt16 address) override
    {
      return isMailbox(address) ? myFuji.mailboxPeek(address, false)
                                : Board::peekOob(address);
    }

    bool poke(uInt16 address, uInt8 value) override
    {
      if(!isWritePage(address))
        return Board::poke(address, value);
      myFuji.mailboxPoke(address, value);
      return false;
    }

    // The debugger never reaches the decode: a store there would launch a
    // network transaction
    bool pokeOob(uInt16 address, uInt8 value) override
    {
      return isWritePage(address) ? false : Board::pokeOob(address, value);
    }

  private:
    // $1800-$1F1F, and the pages that hold it
    static constexpr uInt16 MAILBOX = 0x1800, MAILBOX_END = 0x1F20;
    static constexpr uInt16 PAGES_END = 0x1F40;
    // The write-only control and TX pages
    static constexpr uInt16 WRITES = 0x1D00, WRITES_END = 0x1F00;

    bool fujiBank() const
    {
      return this->getBank() == this->romBankCount() - 1;
    }

    bool isMailbox(uInt16 address) const
    {
      const uInt16 addr = address & 0x1FFF;
      return addr >= MAILBOX && addr < MAILBOX_END && fujiBank();
    }

    bool isWritePage(uInt16 address) const
    {
      const uInt16 addr = address & 0x1FFF;
      return addr >= WRITES && addr < WRITES_END && fujiBank();
    }

  private:
    CartridgeFUJI& myFuji;

  private:
    CartridgeFUJIHybrid() = delete;
    CartridgeFUJIHybrid(const CartridgeFUJIHybrid&) = delete;
    CartridgeFUJIHybrid(CartridgeFUJIHybrid&&) = delete;
    CartridgeFUJIHybrid& operator=(const CartridgeFUJIHybrid&) = delete;
    CartridgeFUJIHybrid& operator=(CartridgeFUJIHybrid&&) = delete;
};

#endif  // CARTRIDGE_FUJI_HYBRID_HXX
