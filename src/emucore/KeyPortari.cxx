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


#include "Event.hxx"
#include "Serializer.hxx"
#include "System.hxx"
#include "KeyPortari.hxx"

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
KeyPortari::KeyPortari(const Event& event, const System& system)
  : myEvent{event},
    mySystem{system}
{
  myLeftController = std::make_unique<KPControl>(
      *this, Controller::Jack::Left, event, system);
  myRightController = std::make_unique<KPControl>(
      *this, Controller::Jack::Right, event, system);
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
int KeyPortari::busCode()
{
  catchUp();
  return myBus;
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
void KeyPortari::chipEnable(bool level)
{
  // The firmware's pin-change interrupt releases the bus on a falling edge
  catchUp();
  if(myEnable && !level)
    keyUp();
  myEnable = level;
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
void KeyPortari::catchUp()
{
  const uInt64 now = mySystem.cycles();
  const Int32 value = myEvent.hasTransitions()
      ? myEvent.get(Event::KeyPortariKey, myEvent.windowPosition(now))
      : myEvent.get(Event::KeyPortariKey);

  if(value != myHostValue)
  {
    myHostValue = value;
    if(value & 0x100)
    {
      keyDown((value & 0xFF) - 1);
      myRepeatAt = now + REPEAT_DELAY;
    }
    else
      keyUp();
  }

  // The keyboard repeats the last key pressed for as long as it is held
  if((myHostValue & 0xFF) != 0 && now >= myRepeatAt)
  {
    keyDown((myHostValue & 0xFF) - 1);
    while(myRepeatAt <= now)
      myRepeatAt += REPEAT_PERIOD;
  }
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
void KeyPortari::keyDown(int code)
{
  // The chip enable is low when the console drives it low, or, while the
  // joysticks are forwarded, when the left one is pushed right
  const bool stickRight = myBus < 0 && myEvent.get(Event::LeftJoystickRight) != 0;
  if(code < 0 || !myEnable || stickRight)
    return;
  myBus = code & 0x7F;
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
bool KeyPortari::save(Serializer& out) const
{
  try
  {
    out.putInt(static_cast<uInt32>(myHostValue));
    out.putInt(static_cast<uInt32>(myBus));
    out.putBool(myEnable);
    out.putLong(myRepeatAt);
  }
  catch(...)
  {
    cerr << "ERROR: KeyPortari::save() exception\n";
    return false;
  }
  return true;
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
bool KeyPortari::load(Serializer& in)
{
  try
  {
    myHostValue = static_cast<Int32>(in.getInt());
    myBus = static_cast<int>(in.getInt());
    myEnable = in.getBool();
    myRepeatAt = in.getLong();
  }
  catch(...)
  {
    cerr << "ERROR: KeyPortari::load() exception\n";
    return false;
  }
  return true;
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
bool KeyPortari::KPControl::read(DigitalPin pin)
{
  if(pin != DigitalPin::Six)
  {
    const int code = myHandler.busCode();
    if(code >= 0)
    {
      // Bit 7 is the chip enable, which the adapter never drives; with the
      // forwarded joystick cut off, the line reads high
      const int bit = (myJack == Jack::Right ? 0 : 4) + std::to_underlying(pin);
      return bit == 7 || ((code >> bit) & 1) != 0;
    }
  }
  return Joystick::read(pin);
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
void KeyPortari::KPControl::write(DigitalPin pin, bool value)
{
  if(myJack == Jack::Left && pin == DigitalPin::Four)
    myHandler.chipEnable(value);
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
bool KeyPortari::KPControl::save(Serializer& out) const
{
  // The left jack carries the adapter's own state
  return Controller::save(out) && (myJack != Jack::Left || myHandler.save(out));
}

// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
bool KeyPortari::KPControl::load(Serializer& in)
{
  return Controller::load(in) && (myJack != Jack::Left || myHandler.load(in));
}
