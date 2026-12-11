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


#ifndef KEYPORTARI_HXX
#define KEYPORTARI_HXX

class Event;
class System;

#include "bspf.hxx"
#include "Joystick.hxx"

/**
  Al-Nafuur's KeyPortari (github.com/Al-Nafuur/KeyPortari, MIT) in its 7-bit
  ASCII mode: a PS/2 keyboard adapter on both joystick jacks.  While a key is
  held it drives the key's code on SWCHA bits 0-6 (bits 0-3 on the right
  jack's pins 1-4, bits 4-6 on the left jack's pins 1-3) and cuts the
  joysticks it forwards; otherwise the lines float and those joysticks pass
  through.  SWCHA bit 7, the left jack's pin 4, is its chip enable, an input
  on its microcontroller: a key pressed while the line is low is dropped, and
  taking it low releases the bus.

  The firmware's quirks are kept, because a program written here must work on
  the real adapter: there is no strobe, releasing any key floats the bus even
  while another is held, and the keyboard's typematic repeat presents the key
  again 500 ms after it went down, then every 92 ms.

  The host drives one event, Event::KeyPortariKey:
    bits 0-7   the code of the key the keyboard repeats (the last one pressed
               and still held) plus one, 0 when there is none
    bit 8      the latest change was a key going down (a make), not up
    bits 9-30  bumped on every make and every release, so each one shows
*/
class KeyPortari
{
  public:
    KeyPortari(const Event& event, const System& system);
    ~KeyPortari() = default;

    /**
      The two jacks; the console takes ownership of both.
    */
    unique_ptr<Controller>& leftController()  { return myLeftController;  }
    unique_ptr<Controller>& rightController() { return myRightController; }

    /**
      The code on the bus now, or -1 while the lines float.
    */
    int busCode();

    /**
      The console drove the chip enable (SWCHA bit 7) to 'level'.
    */
    void chipEnable(bool level);

    bool save(Serializer& out) const;
    bool load(Serializer& in);

  private:
    // Apply the host's makes, releases and typematic repeats up to now
    void catchUp();
    void keyDown(int code);
    void keyUp() { myBus = -1; }

    class KPControl : public Joystick
    {
      public:
        KPControl(KeyPortari& handler, Jack jack, const Event& event,
                  const System& system)
          : Joystick(jack, event, system, Controller::Type::KeyPortari),
            myHandler{handler} { }
        ~KPControl() override = default;

        using Joystick::read;
        bool read(DigitalPin pin) override;
        void write(DigitalPin pin, bool value) override;
        bool save(Serializer& out) const override;
        bool load(Serializer& in) override;
        string name() const override { return "KeyPortari"; }

      private:
        KeyPortari& myHandler;

        // Following constructors and assignment operators not supported
        KPControl() = delete;
        KPControl(const KPControl&) = delete;
        KPControl(KPControl&&) = delete;
        KPControl& operator=(const KPControl&) = delete;
        KPControl& operator=(KPControl&&) = delete;
    };

  private:
    const Event&  myEvent;
    const System& mySystem;

    unique_ptr<Controller> myLeftController, myRightController;

    Int32  myHostValue{0};   // the event's value as last applied
    int    myBus{-1};        // the code driven, or -1 floating
    bool   myEnable{true};   // the chip enable, as the console drives it
    uInt64 myRepeatAt{0};    // the next typematic repeat, in CPU cycles

    static constexpr uInt64 CPU_HZ = 1193182;
    static constexpr uInt64 REPEAT_DELAY = CPU_HZ / 2;          // 500 ms
    static constexpr uInt64 REPEAT_PERIOD = CPU_HZ * 10 / 109;  // 10.9 a second

  private:
    // Following constructors and assignment operators not supported
    KeyPortari() = delete;
    KeyPortari(const KeyPortari&) = delete;
    KeyPortari(KeyPortari&&) = delete;
    KeyPortari& operator=(const KeyPortari&) = delete;
    KeyPortari& operator=(KeyPortari&&) = delete;
};

#endif
