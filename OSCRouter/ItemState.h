// Copyright (c) 2018 Electronic Theatre Controls, Inc., http://www.etcconnect.com
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

#pragma once
#ifndef ITEM_STATE_H
#define ITEM_STATE_H

#include <vector>

class QColor;
class QString;

////////////////////////////////////////////////////////////////////////////////

class ItemState
{
public:
  enum EnumState
  {
    STATE_UNINITIALIZED = 0,
    STATE_CONNECTING,
    STATE_CONNECTED,
    STATE_NOT_CONNECTED,

    STATE_COUNT
  };

  ItemState() = default;

  EnumState state = STATE_UNINITIALIZED;
  bool activity = false;
  bool dirty = false;

  static void GetStateName(EnumState state, QString& name);
  static void GetStateColor(EnumState state, QColor& color);
};

////////////////////////////////////////////////////////////////////////////////

class ItemStateTable
{
public:
  typedef size_t ID;
  typedef std::vector<ItemState> LIST;

  ItemStateTable() = default;

  virtual void Clear();
  virtual void Reset();
  virtual void Deactivate();
  virtual void Sync(ItemStateTable& other);
  virtual bool GetDirty() const { return m_Dirty; }
  virtual ID Register();
  virtual void Update(ID id, const ItemState& other);
  virtual bool GetMuteAllIncoming() const { return m_MuteAllIncoming; }
  virtual void SetMuteAllIncoming(bool b) { m_MuteAllIncoming = b; }
  virtual bool GetMuteAllOutgoing() const { return m_MuteAllOutgoing; }
  virtual void SetMuteAllOutgoing(bool b) { m_MuteAllOutgoing = b; }

  // Mute has its own ID per route. Don't store it in ItemState: those entries are
  // shared by every route with the same address, so muting one would mute them all.
  virtual ID RegisterRouteMute(bool mute);
  virtual void MuteRoute(ID id, bool b);
  virtual bool IsRouteMuted(ID id) const;

  virtual const ItemState* GetItemState(ID id) const;
  virtual const LIST& GetList() const { return m_List; }

  static const ID sm_Invalid_Id;

private:
  bool m_MuteAllIncoming = false;
  bool m_MuteAllOutgoing = false;
  LIST m_List;
  std::vector<bool> m_RouteMutes;
  bool m_Dirty = false;
  bool m_MuteDirty = false;
};

////////////////////////////////////////////////////////////////////////////////

#endif
