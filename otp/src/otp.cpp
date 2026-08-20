#include "otp/otp.h"
#include <array>

namespace otp
{
constexpr std::array<char, 12> kHeader = {'O', 'T', 'P', '-', 'E', '1', '.', '5', '9', 0, 0, 0};

constexpr uint16_t kMessageTypeTransform = 1;
constexpr uint16_t kMessageTypeAdvert = 2;

constexpr uint16_t kAdvertTypeModule = 1;
constexpr uint16_t kAdvertTypeName = 2;
constexpr uint16_t kAdvertTypeSystem = 3;

constexpr uint16_t kAdvertModuleTypeList = 1;
constexpr uint16_t kAdvertModuleNameList = 1;
constexpr uint16_t kAdvertModuleSystemList = 1;

constexpr uint16_t kPoint = 1;
constexpr uint16_t kModule = 1;

constexpr uint16_t kPosModule = 1;
constexpr uint16_t kPosVelAccelModule = 2;
constexpr uint16_t kRotModule = 3;
constexpr uint16_t kRotVelAccelModule = 4;
constexpr uint16_t kScaleModule = 5;
constexpr uint16_t kFrameModule = 6;
constexpr uint16_t kEdgifyModule = 7;

constexpr uint16_t kESTAManufacturerId = 0;
constexpr uint16_t kETCManufacturerId = 0x6574;

bool FuzzyCompare(float a, float b)
{
  if (qFuzzyIsNull(a))
    return qFuzzyIsNull(b);

  return !qFuzzyIsNull(b) && qFuzzyCompare(a, b);
}

void InitDataStream(QDataStream& st)
{
  st.setByteOrder(QDataStream::BigEndian);
  st.setFloatingPointPrecision(QDataStream::SinglePrecision);
}

Version GetVersion()
{
  return {1, 0, 0, 5};
}

QString ModuleTypeText(ModuleType module_type)
{
  switch (module_type)
  {
    case ModuleType::kPos: return QLatin1String("pos");
    case ModuleType::kPosVelAccel: return QLatin1String("posVelAccel");
    case ModuleType::kRot: return QLatin1String("rot");
    case ModuleType::kRotVelAccel: return QLatin1String("rotVelAccel");
    case ModuleType::kScale: return QLatin1String("scale");
    case ModuleType::kFrame: return QLatin1String("frame");
    case ModuleType::kEdgify: return QLatin1String("edgify");
    default: break;
  }

  return QString::number(static_cast<int>(module_type));
}

QString ModuleTypesText(const ModuleTypeList& module_types)
{
  QString text;

  for (ModuleTypeList::const_iterator i = module_types.begin(); i != module_types.end(); ++i)
  {
    if (!text.isEmpty())
      text += QLatin1String(", ");

    text += ModuleTypeText(*i);
  }

  return text;
}

bool Edgify::operator==(const Edgify& other) const
{
  return fixture_type == other.fixture_type && version == other.version && rdm_uid == other.rdm_uid && address == other.address && universe == other.universe && FuzzyCompare(pan, other.pan) &&
         FuzzyCompare(tilt, other.tilt) && focus_equivalent_dmx == other.focus_equivalent_dmx && zoom_equivalent_dmx == other.zoom_equivalent_dmx && focus_dmx_loopback == other.focus_dmx_loopback &&
         zoom_dmx_loopback == other.zoom_dmx_loopback && distance_measurement == other.distance_measurement && distance_uncertainty == other.distance_uncertainty && status == other.status;
}

QString Modules::toString() const
{
  QString str;

  if (pos.has_value())
    str = QStringLiteral("pos(%1, %2, %3)").arg(pos->x).arg(pos->y).arg(pos->z);

  if (pos_vel_accel.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("posVel(%1, %2, %3)").arg(pos_vel_accel->vel.x).arg(pos_vel_accel->vel.y).arg(pos_vel_accel->vel.z);
    str += QStringLiteral(", posAccel(%1, %2, %3)").arg(pos_vel_accel->accel.x).arg(pos_vel_accel->accel.y).arg(pos_vel_accel->accel.z);
  }

  if (rot.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("rot(%1, %2, %3)").arg(rot->x).arg(rot->y).arg(rot->z);
  }

  if (rot_vel_accel.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("rotVel(%1, %2, %3)").arg(rot_vel_accel->vel.x).arg(rot_vel_accel->vel.y).arg(rot_vel_accel->vel.z);
    str += QStringLiteral(", rotAccel(%1, %2, %3)").arg(rot_vel_accel->accel.x).arg(rot_vel_accel->accel.y).arg(rot_vel_accel->accel.z);
  }

  if (scale.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("scale(%1, %2, %3)").arg(scale->x).arg(scale->y).arg(scale->z);
  }

  if (frame.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("frame(%1, %2, %3)").arg(frame->system).arg(frame->group).arg(frame->point);
  }

  if (edgify.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("edgify(%1:%2 = %3)").arg(edgify->universe).arg(edgify->address).arg(edgify->distance_measurement);
  }

  return str;
}

void Modules::applyFilter(const ModuleTypeList& module_types)
{
  if (pos.has_value() && module_types.find(ModuleType::kPos) == module_types.end())
    pos.reset();

  if (pos_vel_accel.has_value() && module_types.find(ModuleType::kPosVelAccel) == module_types.end())
    pos_vel_accel.reset();

  if (rot.has_value() && module_types.find(ModuleType::kRot) == module_types.end())
    rot.reset();

  if (rot_vel_accel.has_value() && module_types.find(ModuleType::kRotVelAccel) == module_types.end())
    rot_vel_accel.reset();

  if (scale.has_value() && module_types.find(ModuleType::kScale) == module_types.end())
    scale.reset();

  if (frame.has_value() && module_types.find(ModuleType::kFrame) == module_types.end())
    frame.reset();

  if (edgify.has_value() && module_types.find(ModuleType::kEdgify) == module_types.end())
    edgify.reset();
}

bool Point::isExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kTransformDataLossTimeout).count();
}

QString Point::toString() const
{
  QString str = QStringLiteral("cid(%1), name(%2), priority(%3)").arg(cid.toString(QUuid::WithoutBraces)).arg(name).arg(priority);

  QString modules_str = modules.toString();
  if (!modules_str.isEmpty())
    str += QLatin1String(", ") + modules_str;

  str += QStringLiteral(", time(%1)").arg(timestamp);

  return str;
}

bool System::isExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kAdvertDataLossTimeout).count();
}

bool Endpoint::isExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kAdvertDataLossTimeout).count();
}

QString Endpoint::toString() const
{
  QString ips;
  for (AddrList::const_iterator i = addrs.begin(); i != addrs.end(); ++i)
  {
    if (i->isEmpty())
      continue;

    if (!ips.isEmpty())
      ips += QLatin1String(", ");
    ips += *i;
  }

  QString str = QStringLiteral("name(%1), ips(%2)").arg(name).arg(ips);
  if (!module_types.empty())
    str += QStringLiteral(", mods(%1)").arg(ModuleTypesText(module_types));
  return str;
}

Network::Node::Node(Network& parent)
  : network_(parent)
{
  network_.RegisterNode(this, true);
}

Network::Node::~Node()
{
  network_.RegisterNode(this, false);
}

Network::~Network()
{
  nodes_.clear();
  UpdateMulticastJoins();
}

void Network::Tick(qint64 timeout /*= 10*/)
{
  QElapsedTimer timer;
  timer.start();

  do
  {
    if (!recv_sock_)
      break;

    if (recv_sock_->state() != QUdpSocket::BoundState)
      UpdateMulticastJoins();  // attempt to heal recv_sock_

    if (!recv_sock_ || recv_sock_->state() != QUdpSocket::BoundState)
      break;  // no bound socket

    if (!recv_sock_->waitForReadyRead(0))
      break;  // nothing to read

    qint64 size = recv_sock_->pendingDatagramSize();
    if (size < 1)
      break;  // nothing to read

    datagram_.resize(size);
    QHostAddress addr;
    qint64 size_read = recv_sock_->readDatagram(datagram_.data(), datagram_.size(), &addr);
    if (size_read < 1)
      break;  // nothing read

    datagram_.resize(size_read);
    for (NodeList::const_iterator i = nodes_.begin(); i != nodes_.end(); ++i)
      i->first->Recv(addr, datagram_);

  } while (timer.elapsed() < timeout);

  for (NodeList::const_iterator i = nodes_.begin(); i != nodes_.end(); ++i)
    i->first->Tick();
}

void Network::RegisterNode(Node* node, bool b)
{
  if (!node)
    return;

  if (b)
  {
    nodes_.insert(std::make_pair(node, AddrList()));
    return;
  }

  NodeList::iterator i = nodes_.find(node);
  if (i == nodes_.end())
    return;  // no such node

  bool had_subs = !i->second.empty();
  nodes_.erase(i);
  if (had_subs)
    UpdateMulticastJoins();
}

void Network::JoinMulticastGroup(Node* node, const QString& addr, bool b)
{
  if (!node)
    return;

  NodeList::iterator node_iter = nodes_.find(node);
  if (node_iter == nodes_.end())
    return;  // no such node

  AddrList& subs = node_iter->second;
  if (b)
  {
    if (subs.insert(addr).second)
      UpdateMulticastJoins();
  }
  else if (subs.erase(addr) != 0)
    UpdateMulticastJoins();
}

void Network::UpdateMulticastJoins()
{
  // get global multicast subscription list
  AddrList subs;
  for (NodeList::const_iterator i = nodes_.begin(); i != nodes_.end(); ++i)
    subs.insert(i->second.begin(), i->second.end());

  // leave multicast groups that no longer have subscribers
  for (MulticastJoinsList::iterator joins_iter = joins_.begin(); joins_iter != joins_.end();)
  {
    const QString& addr = joins_iter->first;
    if (subs.find(addr) != subs.end())
    {
      ++joins_iter;
      continue;  // still has subscribers
    }

    // leave multicast group
    if (recv_sock_ && recv_sock_->state() == QUdpSocket::BoundState)
    {
      QHostAddress haddr(addr);
      InterfaceList& ifaces = joins_iter->second;
      for (InterfaceList::const_iterator iface_iter = ifaces.begin(); iface_iter != ifaces.end(); ++iface_iter)
      {
        if (recv_sock_->leaveMulticastGroup(haddr, *iface_iter))
          Log(QStringLiteral("recv socket left multicast group %1 on interface %2").arg(haddr.toString()).arg(InterfaceDescription(*iface_iter)));
        else
          Log(QStringLiteral("recv socket multicast leave group %1 failed on interface %2, error %3").arg(haddr.toString()).arg(InterfaceDescription(*iface_iter)).arg(recv_sock_->errorString()),
              QtCriticalMsg);
      }
    }

    joins_.erase(joins_iter++);
  }

  if (subs.empty())
  {
    recv_sock_.reset();
    joins_.clear();
    return;
  }

  if (!recv_sock_)
  {
    recv_sock_ = std::make_shared<QUdpSocket>();
    joins_.clear();
  }

  // join multicast groups that new subscribers
  QList<QNetworkInterface> ifaces = QNetworkInterface::allInterfaces();
  for (AddrList::const_iterator subs_iter = subs.begin(); subs_iter != subs.end(); ++subs_iter)
  {
    const QString& addr = *subs_iter;

    QHostAddress haddr(addr);
    for (QList<QNetworkInterface>::const_iterator iface_iter = ifaces.begin(); iface_iter != ifaces.end(); ++iface_iter)
    {
      const QNetworkInterface& iface = *iface_iter;
      if (!iface.flags().testFlag(QNetworkInterface::IsUp) || !iface.flags().testFlag(QNetworkInterface::IsRunning))
        continue;

      if (recv_sock_->state() != QUdpSocket::BoundState)
      {
        if (recv_sock_->bind(QHostAddress::AnyIPv4, kPort, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint))
          Log(QStringLiteral("recv socket bound to port %1").arg(kPort));
        else
          Log(QStringLiteral("recv socket bind failed on port %1, error %2").arg(kPort).arg(recv_sock_->errorString()), QtCriticalMsg);

        joins_.clear();
      }

      if (recv_sock_->state() != QUdpSocket::BoundState || DidJoin(addr, iface))
        continue;

      if (recv_sock_->joinMulticastGroup(haddr, iface))
      {
        Log(QStringLiteral("recv socket joined multicast group %1 on interface %2").arg(haddr.toString()).arg(InterfaceDescription(iface)));
        joins_[addr].push_back(iface);
      }
      else
        Log(QStringLiteral("recv socket multicast join group %1 failed on interface %2, error %3").arg(haddr.toString()).arg(InterfaceDescription(iface)).arg(recv_sock_->errorString()),
            QtCriticalMsg);
    }
  }
}

bool Network::DidJoin(const QString& addr, const QNetworkInterface& iface) const
{
  MulticastJoinsList::const_iterator join_iter = joins_.find(addr);
  if (join_iter == joins_.end())
    return false;

  const InterfaceList& ifaces = join_iter->second;
  if (ifaces.empty())
    return false;

  QString ifaceAddr = GetInterfaceAddr(iface);
  if (ifaceAddr.isEmpty())
    return false;

  for (InterfaceList::const_iterator iface_iter = ifaces.begin(); iface_iter != ifaces.end(); ++iface_iter)
  {
    if (GetInterfaceAddr(*iface_iter) == ifaceAddr)
      return true;
  }

  return false;
}

QString Network::GetInterfaceAddr(const QNetworkInterface& iface)
{
  QList<QNetworkAddressEntry> entries = iface.addressEntries();
  for (QList<QNetworkAddressEntry>::const_iterator i = entries.begin(); i != entries.end(); ++i)
  {
    QHostAddress haddr = i->ip();
    if (haddr.protocol() == QAbstractSocket::IPv4Protocol)
      return haddr.toString();
  }

  return QString();
}

void Network::Send(const QByteArray& datagram, const QHostAddress& addr)
{
  if (addr.isMulticast())
  {
    if (send_socks_.empty())
    {
      if (ifaces_.empty())
      {
        InterfaceList ifaces;

        QList<QNetworkInterface> all_ifaces = QNetworkInterface::allInterfaces();
        for (QList<QNetworkInterface>::const_iterator iface_iter = all_ifaces.begin(); iface_iter != all_ifaces.end(); ++iface_iter)
        {
          const QNetworkInterface& iface = *iface_iter;
          if (iface.flags().testFlag(QNetworkInterface::IsUp) && iface.flags().testFlag(QNetworkInterface::IsRunning))
            ifaces.push_back(iface);
        }

        AddSendSockets(ifaces);
      }
      else
        AddSendSockets(ifaces_);
    }

    bool sent_at_least_once = false;
    for (SocketList::iterator i = send_socks_.begin(); i != send_socks_.end(); ++i)
    {
      if ((*i)->writeDatagram(datagram, addr, kPort) >= 0)
        sent_at_least_once = true;
    }

    if (sent_at_least_once)
      return;
  }

  // unicast or failed to send multicast on at least one interface, so let OS try
  QUdpSocket sock;
  if (sock.writeDatagram(datagram, addr, kPort) >= 0)
  {
    write_error_.reset();
    return;
  }

  if (!write_error_.has_value() || write_error_.value() != sock.error())
  {
    write_error_ = sock.error();
    Log(QStringLiteral("send socket writeDatagram %1:%2 failed with error %3").arg(addr.toString()).arg(kPort).arg(sock.errorString()), QtCriticalMsg);
  }
}

void Network::AddSendSockets(const InterfaceList& ifaces)
{
  for (InterfaceList::const_iterator iface_iter = ifaces.begin(); iface_iter != ifaces.end(); ++iface_iter)
  {
    const QNetworkInterface& iface = *iface_iter;
    QList<QNetworkAddressEntry> entries = iface.addressEntries();
    for (QList<QNetworkAddressEntry>::const_iterator entry_iter = entries.begin(); entry_iter != entries.end(); ++entry_iter)
    {
      QHostAddress entry_addr = entry_iter->ip();
      if (entry_addr.protocol() == QAbstractSocket::IPv4Protocol)
      {
        UdpSocket sock = std::make_shared<QUdpSocket>();
        if (sock->bind(entry_addr))
        {
          Log(QStringLiteral("send socket bound to interface %1").arg(entry_addr.toString()));
          sock->setMulticastInterface(iface);
        }
        else
          Log(QStringLiteral("send socket bind failed on interface %1").arg(entry_addr.toString()), QtCriticalMsg);

        send_socks_.push_back(sock);
        break;
      }
    }
  }
}

void Network::SetInterfaces(const InterfaceList& ifaces)
{
  ifaces_ = ifaces;
  send_socks_.clear();
}

void Network::NetworkChanged()
{
  UpdateMulticastJoins();
  send_socks_.clear();
}

void Network::Log(const QString& text, QtMsgType type /*= QtInfoMsg*/)
{
  if (callbacks_)
    callbacks_->NetworkCallback_Log(LogMsg(QLatin1String("[Network ] ") + text, type));
}

QString Network::InterfaceDescription(const QNetworkInterface& iface)
{
  QString desc = iface.humanReadableName();

  QString ip = GetInterfaceAddr(iface);
  if (!ip.isEmpty())
  {
    if (desc.isEmpty())
      return ip;

    desc += QStringLiteral(" (%1)").arg(ip);
  }

  return desc;
}

QByteArray Message::ToProtocolString(const QString& str)
{
  const qsizetype kMaxLength = 31;

  QByteArray utf8;
  QString chopped = str.left(kMaxLength);
  for (;;)
  {
    utf8 = chopped.toUtf8();
    if (utf8.size() <= kMaxLength)
      break;

    int old_size = chopped.size();
    chopped.chop(1);
    if (chopped.size() >= old_size)
    {
      // chop failed, prevent infinite loop
      utf8.clear();
      break;
    }
  }

  // null terminator padding
  int size = utf8.size();
  utf8.resize(kMaxLength + 1);
  for (; size < utf8.size(); ++size)
    utf8[size] = 0;

  return utf8;
}

QString Message::FromProtocolString(const QByteArray& str)
{
  return QString::fromUtf8(str.constData());
}

Message::Message(const Props& props)
  : props_(props)
{
}

bool Message::FromDatagram(const QByteArray& datagram)
{
  props_ = Props();

  if (!datagram.startsWith(QByteArray::fromRawData(kHeader.data(), static_cast<int>(kHeader.size()))))
    return false;  // invalid header

  QDataStream st(datagram);
  InitDataStream(st);
  st.startTransaction();
  st.skipRawData(static_cast<int>(kHeader.size()));

  uint16_t type = 0;
  uint16_t length = 0;
  uint8_t footer_options = 0;
  uint8_t footer_length = 0;
  st >> type >> length >> footer_options >> footer_length;

  QByteArray cid;
  cid.resize(16);
  st.readRawData(cid.data(), cid.size());

  uint8_t options = 0;
  uint32_t reserved = 0;
  st >> props_.folio >> props_.page >> props_.last_page >> options >> reserved;

  QByteArray name;
  name.resize(32);
  st.readRawData(name.data(), name.size());
  if (!st.commitTransaction())
    return false;  // invalid OTP layer

  props_.cid = QUuid::fromRfc4122(cid);
  props_.name = FromProtocolString(name);

  switch (type)
  {
    case kMessageTypeTransform:
    {
      props_.type = Type::kTransform;
      if (!FromDatagramTransform(st))
        return false;
    }
    break;

    case kMessageTypeAdvert:
    {
      props_.type = Type::kAdvert;
      if (!FromDatagramAdvert(st))
        return false;
    }
    break;

    default: return false;
  }

  return true;
}

bool Message::FromDatagramTransform(QDataStream& st)
{
  uint16_t type = 0;
  uint16_t length = 0;
  SystemNumber system_number = 0;
  TimestampNumber timestamp = 0;
  uint8_t options = 0;
  uint32_t reserved = 0;
  st.startTransaction();
  st >> type >> length >> system_number >> timestamp >> options >> reserved;
  if (!st.commitTransaction() || type != kPoint)
    return false;

  System& system = props_.systems[system_number];
  system.timestamp = timestamp;

  if (((options >> 7) & 0x1) != 0)
    system.full_point_set = true;

  // read all points
  while (!st.atEnd())
  {
    st.startTransaction();
    st >> type >> length;
    if (!st.commitTransaction())
      return false;

    if (type != kModule)
    {
      // skip unknown point layer
      if (st.skipRawData(length) < 0)
        return false;

      continue;
    }

    qint64 module_end_pos = st.device()->pos() + length;

    PriorityNumber priority = 0;
    GroupNumber group_number = 0;
    PointNumber point_number = 0;
    st.startTransaction();
    st >> priority >> group_number >> point_number >> timestamp >> options >> reserved;
    if (!st.commitTransaction())
      return false;

    Point point;
    point.cid = props_.cid;
    point.name = props_.name;
    point.priority = priority;
    point.timestamp = timestamp;

    // read all modules
    while (!st.atEnd() && st.device()->pos() < module_end_pos)
    {
      uint16_t manufacturer_id = 0;
      st.startTransaction();
      st >> manufacturer_id >> length >> type;
      if (!st.commitTransaction() || length < sizeof(type))
        return false;

      length -= sizeof(type);

      switch (manufacturer_id)
      {
        case kESTAManufacturerId:
        {
          switch (type)
          {
            case kPosModule:
            {
              Vector3 p;
              st.startTransaction();
              st >> options >> p.x >> p.y >> p.z;
              if (!st.commitTransaction())
                return false;

              if ((options >> 7 & 0x1) != 0)
              {
                p.x *= 1000;
                p.y *= 1000;
                p.z *= 1000;
              }

              point.modules.pos = p;
            }
            break;

            case kPosVelAccelModule:
            {
              VelAccel va;
              st.startTransaction();
              st >> va.vel.x >> va.vel.y >> va.vel.z >> va.accel.x >> va.accel.y >> va.accel.z;
              if (!st.commitTransaction())
                return false;

              point.modules.pos_vel_accel = va;
            }
            break;

            case kRotModule:
            {
              Vector3u r;
              st.startTransaction();
              st >> r.x >> r.y >> r.z;
              if (!st.commitTransaction())
                return false;

              point.modules.rot = r;
            }
            break;

            case kRotVelAccelModule:
            {
              VelAccel va;
              st.startTransaction();
              st >> va.vel.x >> va.vel.y >> va.vel.z >> va.accel.x >> va.accel.y >> va.accel.z;
              if (!st.commitTransaction())
                return false;

              point.modules.rot_vel_accel = va;
            }
            break;

            case kScaleModule:
            {
              Vector3 s;
              st.startTransaction();
              st >> s.x >> s.y >> s.z;
              if (!st.commitTransaction())
                return false;

              point.modules.scale = s;
            }
            break;

            case kFrameModule:
            {
              Frame frame;
              st.startTransaction();
              st >> frame.system >> frame.group >> frame.point;
              if (!st.commitTransaction())
                return false;

              point.modules.frame = frame;
            }
            break;

            default:
            {
              // skip non-standard module
              if (st.skipRawData(length) < 0)
                return false;
            }
            break;
          }
        }
        break;

        case kETCManufacturerId:
        {
          switch (type)
          {
            case kEdgifyModule:
            {
              Edgify edgify;
              st.startTransaction();
              st >> edgify.fixture_type >> edgify.version >> edgify.rdm_uid >> edgify.address >> edgify.universe >> edgify.pan >> edgify.tilt >> edgify.focus_equivalent_dmx >>
                  edgify.zoom_equivalent_dmx >> edgify.focus_dmx_loopback >> edgify.zoom_dmx_loopback >> edgify.distance_measurement >> edgify.distance_uncertainty >> edgify.status;
              if (!st.commitTransaction())
                return false;

              point.modules.edgify = edgify;
            }
            break;

            default:
            {
              // skip non-standard module
              if (st.skipRawData(length) < 0)
                return false;
            }
            break;
          }
        }
        break;

        default:
        {
          // skip non-standard module
          if (st.skipRawData(length) < 0)
            return false;
        }
        break;
      }
    }

    // update point if new, >= priority than exisiting
    std::pair<PointList::iterator, bool> insert_result = system.groups[group_number].points.insert(std::make_pair(point_number, Point()));
    if (insert_result.second || point.priority >= insert_result.first->second.priority)
      insert_result.first->second = point;
  }

  return true;
}

bool Message::FromDatagramAdvert(QDataStream& st)
{
  uint16_t type = 0;
  uint16_t length = 0;
  uint32_t reserved = 0;
  st.startTransaction();
  st >> type >> length >> reserved;
  if (!st.commitTransaction())
    return false;

  switch (type)
  {
    case kAdvertTypeModule:
    {
      props_.advert.type = AdvertType::kModule;

      st.startTransaction();
      st >> type >> length >> reserved;
      if (!st.commitTransaction() || type != kAdvertModuleTypeList)
        return false;

      uint16_t manufacturer_id = 0;
      uint16_t module_number = 0;
      while (!st.atEnd())
      {
        st.startTransaction();
        st >> manufacturer_id >> module_number;
        if (!st.commitTransaction())
          return false;

        switch (manufacturer_id)
        {
          case kESTAManufacturerId:
          {
            switch (module_number)
            {
              case kPosModule: props_.advert.module_types.insert(ModuleType::kPos); break;
              case kPosVelAccelModule: props_.advert.module_types.insert(ModuleType::kPosVelAccel); break;
              case kRotModule: props_.advert.module_types.insert(ModuleType::kRot); break;
              case kRotVelAccelModule: props_.advert.module_types.insert(ModuleType::kRotVelAccel); break;
              case kScaleModule: props_.advert.module_types.insert(ModuleType::kScale); break;
              case kFrameModule: props_.advert.module_types.insert(ModuleType::kFrame); break;
              default: break;
            }
          }
          break;

          case kETCManufacturerId:
          {
            switch (module_number)
            {
              case kEdgifyModule: props_.advert.module_types.insert(ModuleType::kEdgify); break;
              default: break;
            }
          }
          break;
        }
      }
    }
    break;

    case kAdvertTypeName:
    {
      props_.advert.type = AdvertType::kName;

      uint8_t options = 0;
      st.startTransaction();
      st >> type >> length >> options >> reserved;
      if (!st.commitTransaction() || type != kAdvertModuleNameList)
        return false;

      if (((options >> 7) & 0x1) == 0)
        props_.advert.op = Op::kRequest;
      else
        props_.advert.op = Op::kResponse;

      SystemNumber system_number = 0;
      GroupNumber group_number = 0;
      PointNumber point_number = 0;
      while (!st.atEnd())
      {
        st.startTransaction();
        st >> system_number >> group_number >> point_number;
        QByteArray name;
        name.resize(32);
        st.readRawData(name.data(), name.size());
        if (!st.commitTransaction())
          return false;

        props_.systems[system_number].groups[group_number].points[point_number].name = FromProtocolString(name);
      }
    }
    break;

    case kAdvertTypeSystem:
    {
      props_.advert.type = AdvertType::kSystem;

      uint8_t options = 0;
      st.startTransaction();
      st >> type >> length >> options >> reserved;
      if (!st.commitTransaction() || type != kAdvertModuleSystemList)
        return false;

      if (((options >> 7) & 0x1) == 0)
        props_.advert.op = Op::kRequest;
      else
        props_.advert.op = Op::kResponse;

      SystemNumber system_number = 0;
      while (!st.atEnd())
      {
        st.startTransaction();
        st >> system_number;
        if (!st.commitTransaction())
          return false;

        props_.systems.insert(std::make_pair(system_number, System()));
      }
    }
    break;

    default: return false;
  }

  return true;
}

bool Message::ToDatagram(QByteArray& datagram) const
{
  QDataStream st(&datagram, QIODevice::WriteOnly | QIODevice::Truncate);
  InitDataStream(st);

  st.writeRawData(kHeader.data(), static_cast<int>(kHeader.size()));
  switch (props_.type)
  {
    case Type::kTransform: st << kMessageTypeTransform; break;
    case Type::kAdvert: st << kMessageTypeAdvert; break;
    default: return false;
  }

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint8_t footer = 0;
  uint8_t footer_length = 0;
  st << length_placeholder << footer << footer_length;

  QByteArray raw = props_.cid.toRfc4122();
  st.writeRawData(raw.data(), raw.size());

  uint8_t options = 0;
  uint32_t reserved = 0;
  st << props_.folio << props_.page << props_.last_page << options << reserved;

  raw = ToProtocolString(props_.name);
  st.writeRawData(raw.data(), raw.size());

  switch (props_.type)
  {
    case Type::kTransform:
    {
      if (!ToDatagramTransform(st))
        return false;
    }
    break;

    case Type::kAdvert:
    {
      if (!ToDatagramAdvert(st))
        return false;
    }
    break;

    default: return false;
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramTransform(QDataStream& st) const
{
  const SystemList::const_iterator system_iter = props_.systems.begin();
  if (system_iter == props_.systems.end())
    return false;

  SystemNumber system_number = system_iter->first;
  const System& system = system_iter->second;

  st << kPoint;

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint8_t options = 0;
  if (system.full_point_set)
    options = 0x1 << 7;
  uint32_t reserved = 0;
  st << length_placeholder << system_number << system.timestamp << options << reserved;

  for (GroupList::const_iterator group_iter = system.groups.begin(); group_iter != system.groups.end(); ++group_iter)
  {
    GroupNumber group_number = group_iter->first;
    const Group& group = group_iter->second;

    for (PointList::const_iterator point_iter = group.points.begin(); point_iter != group.points.end(); ++point_iter)
    {
      PointNumber point_number = point_iter->first;
      const Point& point = point_iter->second;
      if (!ToDatagramTransformPoint(st, group_number, point_number, point))
        return false;
    }
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramTransformPoint(QDataStream& st, GroupNumber group_number, PointNumber point_number, const Point& point) const
{
  st << kModule;

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint8_t options = 0;
  uint32_t reserved = 0;
  st << length_placeholder << point.priority << group_number << point_number << point.timestamp << options << reserved;

  for (int module_type = 0; module_type < static_cast<int>(ModuleType::kCount); ++module_type)
  {
    if (!ToDatagramTransformModule(st, point.modules, static_cast<ModuleType>(module_type)))
      return false;
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramTransformModule(QDataStream& st, const Modules& modules, ModuleType module_type) const
{
  int64_t length_pos = 0;
  uint16_t length_placeholder = 0;

  switch (module_type)
  {
    case ModuleType::kPos:
    {
      if (!modules.pos.has_value())
        return true;

      uint8_t options = 0;
      st << kESTAManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kPosModule << options << modules.pos->x << modules.pos->y << modules.pos->z;
    }
    break;

    case ModuleType::kPosVelAccel:
    {
      if (!modules.pos_vel_accel.has_value())
        return true;

      st << kESTAManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kPosVelAccelModule << modules.pos_vel_accel->vel.x << modules.pos_vel_accel->vel.y << modules.pos_vel_accel->vel.z << modules.pos_vel_accel->accel.x
         << modules.pos_vel_accel->accel.y << modules.pos_vel_accel->accel.z;
    }
    break;

    case ModuleType::kRot:
    {
      if (!modules.rot.has_value())
        return true;

      st << kESTAManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kRotModule << modules.rot->x << modules.rot->y << modules.rot->z;
    }
    break;

    case ModuleType::kRotVelAccel:
    {
      if (!modules.rot_vel_accel.has_value())
        return true;

      st << kESTAManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kRotVelAccelModule << modules.rot_vel_accel->vel.x << modules.rot_vel_accel->vel.y << modules.rot_vel_accel->vel.z << modules.rot_vel_accel->accel.x
         << modules.rot_vel_accel->accel.y << modules.rot_vel_accel->accel.z;
    }
    break;

    case ModuleType::kScale:
    {
      if (!modules.scale.has_value())
        return true;

      st << kESTAManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kScaleModule << modules.scale->x << modules.scale->y << modules.scale->z;
    }
    break;

    case ModuleType::kFrame:
    {
      if (!modules.frame.has_value())
        return true;

      st << kESTAManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kFrameModule << modules.frame->system << modules.frame->group << modules.frame->point;
    }
    break;

    case ModuleType::kEdgify:
    {
      if (!modules.edgify.has_value())
        return true;

      st << kETCManufacturerId;
      length_pos = st.device()->pos();
      st << length_placeholder << kEdgifyModule << modules.edgify->fixture_type << modules.edgify->version << modules.edgify->rdm_uid << modules.edgify->address << modules.edgify->universe
         << modules.edgify->pan << modules.edgify->tilt << modules.edgify->focus_equivalent_dmx << modules.edgify->zoom_equivalent_dmx << modules.edgify->focus_dmx_loopback
         << modules.edgify->zoom_dmx_loopback << modules.edgify->distance_measurement << modules.edgify->distance_uncertainty << modules.edgify->status;
    }
    break;

    default: return true;
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramAdvert(QDataStream& st) const
{
  switch (props_.advert.type)
  {
    case AdvertType::kModule: st << kAdvertTypeModule; break;
    case AdvertType::kName: st << kAdvertTypeName; break;
    case AdvertType::kSystem: st << kAdvertTypeSystem; break;
    default: return false;
  }

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint32_t reserved = 0;
  st << length_placeholder << reserved;

  switch (props_.advert.type)
  {
    case AdvertType::kModule:
    {
      if (!ToDatagramAdvertModule(st))
        return false;
    }
    break;

    case AdvertType::kName:
    {
      if (!ToDatagramAdvertName(st))
        return false;
    }
    break;

    case AdvertType::kSystem:
    {
      if (!ToDatagramAdvertSystem(st))
        return false;
    }
    break;

    default: return false;
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramAdvertModule(QDataStream& st) const
{
  st << kAdvertModuleTypeList;

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint32_t reserved = 0;
  st << length_placeholder << reserved;

  qint64 modules_pos = st.device()->pos();
  for (ModuleTypeList::const_iterator i = props_.advert.module_types.begin(); i != props_.advert.module_types.end(); ++i)
  {
    switch (*i)
    {
      case ModuleType::kPos: st << kESTAManufacturerId << kPosModule; break;
      case ModuleType::kPosVelAccel: st << kESTAManufacturerId << kPosVelAccelModule; break;
      case ModuleType::kRot: st << kESTAManufacturerId << kRotModule; break;
      case ModuleType::kRotVelAccel: st << kESTAManufacturerId << kRotVelAccelModule; break;
      case ModuleType::kScale: st << kESTAManufacturerId << kScaleModule; break;
      case ModuleType::kFrame: st << kESTAManufacturerId << kFrameModule; break;
      case ModuleType::kEdgify: st << kETCManufacturerId << kEdgifyModule; break;
      default: break;
    }
  }
  if (st.device()->pos() <= modules_pos)
    return false;  // module list may not be empty

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramAdvertName(QDataStream& st) const
{
  st << kAdvertModuleNameList;

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint8_t options = 0;
  uint32_t reserved = 0;
  st << length_placeholder << options << reserved;

  for (SystemList::const_iterator system_iter = props_.systems.begin(); system_iter != props_.systems.end(); ++system_iter)
  {
    SystemNumber system_number = system_iter->first;
    const GroupList& groups = system_iter->second.groups;
    for (GroupList::const_iterator group_iter = groups.begin(); group_iter != groups.end(); ++group_iter)
    {
      GroupNumber group_number = group_iter->first;
      const PointList& points = group_iter->second.points;
      for (PointList::const_iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
      {
        PointNumber point_number = point_iter->first;
        const Point& point = point_iter->second;

        st << system_number << group_number << point_number << ToProtocolString(point.name);
      }
    }
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramAdvertSystem(QDataStream& st) const
{
  st << kAdvertModuleSystemList;

  int64_t length_pos = st.device()->pos();
  uint16_t length_placeholder = 0;
  uint8_t options = 0;
  if (props_.advert.op == Op::kResponse)
    options = 0x1 << 7;
  uint32_t reserved = 0;
  st << length_placeholder << options << reserved;

  for (SystemList::const_iterator i = props_.systems.begin(); i != props_.systems.end(); ++i)
    st << i->first;

  return WriteLength(st, length_pos);
}

bool Message::WriteLength(QDataStream& st, int64_t pos)
{
  int64_t old_pos = st.device()->pos();
  if (!st.device()->seek(pos))
    return false;
  int64_t length = old_pos - pos - sizeof(uint16_t);
  if (length < 0 || length > std::numeric_limits<uint16_t>::max())
    return false;
  st << static_cast<uint16_t>(length);
  return st.device()->seek(old_pos);
}

Discovery::Discovery(Network& network, Mode mode, const QString& name, const QUuid& cid /*= QUuid::createUuid()*/)
  : Node(network)
  , mode_(mode)
{
  props_.type = otp::Message::Type::kAdvert;
  props_.name = name;
  props_.cid = cid;
  UpdateAdvertDatagrams();
  JoinAdvertMulticastGroup(true);
}

void Discovery::SetName(const QString& name)
{
  if (props_.name == name)
    return;

  props_.name = name;
  UpdateAdvertDatagrams();
}

void Discovery::SetCID(const QUuid& cid)
{
  if (props_.cid == cid)
    return;

  props_.cid = cid;
  UpdateAdvertDatagrams();
}

void Discovery::UpdateAdvertDatagrams()
{
  props_.advert.type = otp::Message::AdvertType::kSystem;
  if (!otp::Message(props_).ToDatagram(advert_systems_))
    advert_systems_.clear();

  props_.advert.type = otp::Message::AdvertType::kName;
  if (!otp::Message(props_).ToDatagram(advert_names_))
    advert_names_.clear();
}

void Discovery::Tick()
{
  TickSend();
  TickExpiry();
}

void Discovery::TickSend()
{
  if (advert_timer_.isValid() && advert_timer_.elapsed() < kAdvertRate)
    return;

  QHostAddress haddr(Network::MulticastAdvertIP());

  if ((mode_ == Mode::kSystemNumbers || mode_ == Mode::kAll) && !advert_systems_.isEmpty())
    network_.Send(advert_systems_, haddr);

  if ((mode_ == Mode::kSystemNames || mode_ == Mode::kAll) && !advert_names_.isEmpty())
    network_.Send(advert_names_, haddr);

  advert_timer_.start();
}

void Discovery::Recv(const QHostAddress& addr, const QByteArray& datagram)
{
  Message message;
  if (!message.FromDatagram(datagram) || message.GetProps().type != Message::Type::kAdvert || message.GetProps().advert.op != Message::Op::kResponse)
    return;

  switch (message.GetProps().advert.type)
  {
    case Message::AdvertType::kName:
    case Message::AdvertType::kSystem: AddProducer(addr, message); break;
  }
}

void Discovery::TickExpiry()
{
  for (DiscoveredList::iterator producer_iter = producers_.begin(); producer_iter != producers_.end();)
  {
    // did entire producer expire?
    QUuid cid = producer_iter->first;
    Discovered& producer = producer_iter->second;
    if (producer.endpoint.isExpired())
    {
      // yes, remove
      Discovered copy = producer;
      producers_.erase(producer_iter++);
      if (callbacks_)
        callbacks_->DiscoveryCallback_ProducerChanged(EndpointChange::kExpired, cid, copy);
      continue;
    }

    // check producer's systems
    bool dirty = false;
    for (SystemList::iterator sys_iter = producer.systems.begin(); sys_iter != producer.systems.end();)
    {
      // did entire system expire?
      System& system = sys_iter->second;
      if (system.isExpired())
      {
        // yes, remove
        producer.systems.erase(sys_iter++);
        dirty = true;
        continue;
      }

      // check system's points
      for (GroupList::iterator group_iter = system.groups.begin(); group_iter != system.groups.end();)
      {
        Group& group = group_iter->second;
        for (PointList::iterator point_iter = group.points.begin(); point_iter != group.points.end();)
        {
          // did point expire?
          Point& point = point_iter->second;
          if (point.isExpired())
          {
            // yes, remove
            group.points.erase(point_iter++);
            dirty = true;
            continue;
          }

          ++point_iter;
        }

        // does group have any remaining points?
        if (group.points.empty())
        {
          // nope, remove
          system.groups.erase(group_iter++);
          dirty = true;
          continue;
        }

        ++group_iter;
      }

      ++sys_iter;
    }

    // does producer have any remaining systems?
    if (producer.systems.empty())
    {
      // nope, remove
      Discovered copy = producer;
      producers_.erase(producer_iter++);
      if (callbacks_)
        callbacks_->DiscoveryCallback_ProducerChanged(EndpointChange::kExpired, cid, copy);
      continue;
    }

    if (dirty)
    {
      if (callbacks_)
        callbacks_->DiscoveryCallback_ProducerChanged(EndpointChange::kUpdated, cid, producer);
    }

    ++producer_iter;
  }
}

void Discovery::AddProducer(const QHostAddress& addr, const Message& message)
{
  // NOTE: only *adding* producer points here, incase the producer has more points than fit in a single Message.  Rely on expiry to remove stale points.

  const SystemList& incoming_systems = message.GetProps().systems;
  if (incoming_systems.empty())
    return;  // ignore empty systems, out of spec

  const QUuid& cid = message.GetProps().cid;
  Timepoint now = std::chrono::steady_clock::now();
  QString ip = addr.toString();

  // does this producer exists?
  DiscoveredList::iterator producer_iter = producers_.find(cid);
  if (producer_iter == producers_.end())
  {
    // nope, brand new producer discovered
    Discovered producer;
    producer.endpoint.name = message.GetProps().name;
    producer.endpoint.insertAddr(ip);
    producer.endpoint.received = now;
    producer.systems = incoming_systems;
    for (SystemList::iterator sys_iter = producer.systems.begin(); sys_iter != producer.systems.end(); ++sys_iter)
    {
      System& sys = sys_iter->second;
      sys.received = now;
      for (GroupList::iterator group_iter = sys.groups.begin(); group_iter != sys.groups.end(); ++group_iter)
      {
        Group& group = group_iter->second;
        for (PointList::iterator point_iter = group.points.begin(); point_iter != group.points.end(); ++point_iter)
          point_iter->second.received = now;
      }
    }
    producers_[cid] = producer;

    if (callbacks_)
      callbacks_->DiscoveryCallback_ProducerChanged(EndpointChange::kAppeared, cid, producer);

    return;
  }

  // existing producer, did it change?
  bool dirty = false;
  Discovered& producer = producer_iter->second;
  producer.endpoint.received = now;

  if (producer.endpoint.name != message.GetProps().name)
  {
    producer.endpoint.name = message.GetProps().name;
    dirty = true;
  }

  if (producer.endpoint.insertAddr(ip))
    dirty = true;

  for (SystemList::const_iterator incoming_sys_iter = incoming_systems.begin(); incoming_sys_iter != incoming_systems.end(); ++incoming_sys_iter)
  {
    SystemNumber system_number = incoming_sys_iter->first;
    const System& incoming_system = incoming_sys_iter->second;

    std::pair<SystemList::iterator, bool> sys_insert = producer.systems.insert(std::make_pair(system_number, incoming_system));
    System& system = sys_insert.first->second;
    system.received = now;
    if (sys_insert.second)
    {
      // brand new system
      GroupList& groups = sys_insert.first->second.groups;
      for (GroupList::iterator group_iter = groups.begin(); group_iter != groups.end(); ++group_iter)
      {
        PointList& points = group_iter->second.points;
        for (PointList::iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
          point_iter->second.received = now;
      }
      dirty = true;
      continue;
    }

    // existing system, did it change?
    for (GroupList::const_iterator incoming_group_iter = incoming_system.groups.begin(); incoming_group_iter != incoming_system.groups.end(); ++incoming_group_iter)
    {
      GroupNumber group_number = incoming_group_iter->first;
      const Group& incoming_group = incoming_group_iter->second;

      std::pair<GroupList::iterator, bool> group_insert = system.groups.insert(std::make_pair(group_number, incoming_group));
      if (group_insert.second)
      {
        // brand new group
        PointList& points = group_insert.first->second.points;
        for (PointList::iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
          point_iter->second.received = now;
        dirty = true;
        continue;
      }

      // existing group, did it change?
      Group& group = group_insert.first->second;
      for (PointList::const_iterator incoming_point_iter = incoming_group.points.begin(); incoming_point_iter != incoming_group.points.end(); ++incoming_point_iter)
      {
        PointNumber point_number = incoming_point_iter->first;
        const Point& incoming_point = incoming_point_iter->second;

        std::pair<PointList::iterator, bool> point_insert = group.points.insert(std::make_pair(point_number, incoming_point));
        Point& point = point_insert.first->second;
        point.received = now;
        if (point_insert.second)
        {
          // brand new point
          dirty = true;
          continue;
        }

        // existing point, did it change?
        if (point.name != incoming_point.name)
        {
          point.name = incoming_point.name;
          dirty = true;
        }
      }
    }
  }

  if (dirty && callbacks_)
    callbacks_->DiscoveryCallback_ProducerChanged(EndpointChange::kUpdated, cid, producer);
}

void Discovery::Log(const QString& text, QtMsgType type /*= QtInfoMsg*/)
{
  if (callbacks_)
    callbacks_->DiscoveryCallback_Log(LogMsg(QLatin1String("[Discover] ") + text, type));
}

Consumer::Consumer(Network& network, const QString& name /*= QString()*/, const ModuleTypeList& module_types /*= {}*/, const QUuid& cid /*= QUuid::createUuid()*/)
  : Node(network)
{
  props_.type = otp::Message::Type::kAdvert;
  props_.advert.type = otp::Message::AdvertType::kModule;
  props_.name = name;
  props_.advert.module_types = module_types;
  props_.cid = cid;
  UpdateAdvertDatagram();
}

void Consumer::SetName(const QString& name)
{
  if (props_.name == name)
    return;

  props_.name = name;
  UpdateAdvertDatagram();
}

void Consumer::SetModuleTypes(const ModuleTypeList& module_types)
{
  if (props_.advert.module_types == module_types)
    return;

  props_.advert.module_types = module_types;
  UpdateAdvertDatagram();
}

void Consumer::SetCID(const QUuid& cid)
{
  if (props_.cid == cid)
    return;

  props_.cid = cid;
  UpdateAdvertDatagram();
}

void Consumer::SetSystems(const SystemNumberList& systems)
{
  // add new system
  for (SystemNumberList::const_iterator new_iter = systems.begin(); new_iter != systems.end(); ++new_iter)
  {
    SystemNumber number = *new_iter;
    std::pair<SystemList::iterator, bool> result = systems_.insert(std::make_pair(number, System()));
    if (result.second)
    {
      if (systems_.size() == 1)
        JoinAdvertMulticastGroup(true);

      JoinSystemMulticastGroup(number, true);
    }
  }

  // remove old systems
  for (SystemList::iterator existing_iter = systems_.begin(); existing_iter != systems_.end();)
  {
    SystemNumber number = existing_iter->first;
    if (systems.find(number) != systems.end())
    {
      ++existing_iter;
      continue;  // keep system
    }

    systems_.erase(existing_iter++);
    JoinSystemMulticastGroup(number, false);
    if (systems_.empty())
      JoinAdvertMulticastGroup(false);
  }
}

void Consumer::Tick()
{
  TickAdvert();
  TickProducers();
}

void Consumer::TickAdvert()
{
  if (systems_.empty() || advert_.datagram.isEmpty() || (advert_.timer.isValid() && advert_.timer.elapsed() < kAdvertRate))
    return;

  network_.Send(advert_.datagram, QHostAddress(Network::MulticastAdvertIP()));
  advert_.timer.start();
}

void Consumer::UpdateAdvertDatagram()
{
  if (!otp::Message(props_).ToDatagram(advert_.datagram))
    advert_.datagram.clear();
}

void Consumer::TickProducers()
{
  for (EndpointList::iterator prod_iter = producers_.begin(); prod_iter != producers_.end();)
  {
    Endpoint& producer = prod_iter->second;

    if (producer.isExpired())
    {
      QUuid cid = prod_iter->first;
      Endpoint copy = producer;
      producers_.erase(prod_iter++);
      if (callbacks_)
        callbacks_->ConsumerCallback_ProducerChanged(EndpointChange::kExpired, cid, copy);
    }
    else
      ++prod_iter;
  }
}

void Consumer::Recv(const QHostAddress& addr, const QByteArray& datagram)
{
  Message message;
  if (!message.FromDatagram(datagram))
    return;

  AddProducer(message, addr);
  MergeTransform(message);
}

void Consumer::AddProducer(const Message& message, const QHostAddress& addr)
{
  const Message::Props& props = message.GetProps();
  if (props.type != Message::Type::kTransform)
    return;

  std::pair<EndpointList::iterator, bool> result = producers_.insert(std::make_pair(props.cid, Endpoint()));

  Endpoint& producer = result.first->second;
  producer.received = std::chrono::steady_clock::now();

  if (!producer.insertAddr(addr.toString()) && !result.second && producer.name == props.name)
    return;  // no change

  producer.name = props.name;

  if (callbacks_)
    callbacks_->ConsumerCallback_ProducerChanged(result.second ? EndpointChange::kAppeared : EndpointChange::kUpdated, props.cid, producer);
}

void Consumer::MergeTransform(const Message& message)
{
  const Message::Props& props = message.GetProps();
  if (props.type != Message::Type::kTransform)
    return;

  const SystemList& new_systems = props.systems;
  for (SystemList::const_iterator new_system_iter = new_systems.begin(); new_system_iter != new_systems.end(); ++new_system_iter)
  {
    Frame frame;
    frame.system = new_system_iter->first;

    SystemList::iterator existing_system_iter = systems_.find(frame.system);
    if (existing_system_iter == systems_.end())
      continue;  // no such system

    System& existing_system = existing_system_iter->second;
    GroupList& existing_groups = existing_system.groups;
    const System& new_system = new_system_iter->second;
    const GroupList& new_groups = new_system.groups;
    for (GroupList::const_iterator new_group_iter = new_groups.begin(); new_group_iter != new_groups.end(); ++new_group_iter)
    {
      frame.group = new_group_iter->first;
      const Group& new_group = new_group_iter->second;

      GroupList::iterator existing_group_iter = existing_groups.find(frame.group);
      if (existing_group_iter == existing_groups.end())
      {
        // add new group
        existing_groups[frame.group] = new_group;
        existing_system.timestamp = new_system.timestamp;

        if (callbacks_)
        {
          const PointList& points = new_group.points;
          for (PointList::const_iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
          {
            frame.point = point_iter->first;
            callbacks_->ConsumerCallback_PointChanged(PointChange::kGroupAppeared, frame, point_iter->second);
          }
        }
      }
      else
      {
        // udpate existing group
        Group& existing_group = existing_group_iter->second;
        PointList& existing_points = existing_group.points;
        const PointList& new_points = new_group.points;
        for (PointList::const_iterator new_point_iter = new_points.begin(); new_point_iter != new_points.end(); ++new_point_iter)
        {
          frame.point = new_point_iter->first;
          const Point& new_point = new_point_iter->second;

          PointList::iterator existing_point_iter = existing_points.find(frame.point);
          if (existing_point_iter == existing_points.end())
          {
            // add new point
            existing_points[frame.point] = new_point;
            existing_system.timestamp = new_system.timestamp;

            if (callbacks_)
              callbacks_->ConsumerCallback_PointChanged(PointChange::kPointAppeared, frame, new_point);
          }
          else
          {
            PointChange change = PointChange::kNone;
            Point& existing_point = existing_point_iter->second;
            if (new_point.priority >= existing_point.priority || existing_point.isExpired())
            {
              // udpate point
              if (existing_point != new_point)
              {
                existing_point = new_point;
                change = PointChange::kPointUpdated;
              }

              existing_system.timestamp = new_system.timestamp;
            }

            if (callbacks_)
              callbacks_->ConsumerCallback_PointChanged(change, frame, new_point);
          }
        }
      }
    }
  }
}

void Consumer::Log(const QString& text, QtMsgType type /*= QtInfoMsg*/)
{
  if (callbacks_)
    callbacks_->ConsumerCallback_Log(LogMsg(QLatin1String("[Consumer] ") + text, type));
}

Producer::Producer(Network& network, const QString& name /*= QString()*/, const QUuid& cid /*= QUuid::createUuid()*/)
  : Node(network)
{
  props_.name = name;
  props_.cid = cid;
}

PointChange Producer::SetPoint(const Frame& frame, const Point& point)
{
  SystemList& systems = props_.systems;
  bool had_systems = !systems.empty();

  PointChange change = PointChange::kNone;
  SystemList::iterator system_iter = systems.find(frame.system);
  if (system_iter == systems.end())
  {
    systems[frame.system].groups[frame.group].points[frame.point] = point;
    change = PointChange::kSystemAppeared;
  }
  else
  {
    GroupList& groups = system_iter->second.groups;
    GroupList::iterator group_iter = groups.find(frame.group);
    if (group_iter == groups.end())
    {
      groups[frame.group].points[frame.point] = point;
      change = PointChange::kGroupAppeared;
    }
    else
    {
      PointList& points = group_iter->second.points;
      PointList::iterator point_iter = points.find(frame.point);
      if (point_iter == points.end())
      {
        points[frame.point] = point;
        change = PointChange::kPointAppeared;
      }
      else
      {
        Point& existing_point = point_iter->second;
        if (existing_point != point)
        {
          existing_point = point;
          change = PointChange::kPointUpdated;
        }
      }
    }
  }

  if (!had_systems && !systems.empty())
    JoinAdvertMulticastGroup(true);

  if (change != PointChange::kNone)
    SendPoint(frame, point);

  return change;
}

bool Producer::RemovePoint(const Frame& frame)
{
  SystemList& systems = props_.systems;
  SystemList::iterator system_iter = systems.find(frame.system);
  if (system_iter == systems.end())
    return false;  // no such system

  GroupList& groups = system_iter->second.groups;
  GroupList::iterator group_iter = groups.find(frame.group);
  if (group_iter == groups.end())
    return false;  // no such group

  PointList& points = group_iter->second.points;
  PointList::iterator point_iter = points.find(frame.point);
  if (point_iter == points.end())
    return false;  // no such point

  points.erase(point_iter);

  if (points.empty())
  {
    groups.erase(group_iter);  // no more points, remove entire group

    if (groups.empty())
    {
      systems.erase(system_iter);  // no more groups, remove entire system
      if (systems.empty())
        JoinAdvertMulticastGroup(false);
    }
  }

  return true;
}

bool Producer::RemoveAllPoints()
{
  SystemList& systems = props_.systems;
  if (systems.empty())
    return false;  // no systems

  systems.clear();
  JoinAdvertMulticastGroup(false);
  return true;
}

void Producer::Tick()
{
  TickConsumers();
  TickResend();
}

void Producer::Recv(const QHostAddress& addr, const QByteArray& datagram)
{
  Message request;
  if (!request.FromDatagram(datagram))
    return;

  HandleAdvert(request, addr);
}

void Producer::HandleAdvert(const Message& request, const QHostAddress& addr)
{
  const Message::Props& request_props = request.GetProps();
  if (request_props.type != Message::Type::kAdvert)
    return;

  switch (request_props.advert.type)
  {
    case Message::AdvertType::kModule:
    {
      std::pair<EndpointList::iterator, bool> result = consumers_.insert(std::make_pair(request_props.cid, Endpoint()));

      Endpoint& consumer = result.first->second;
      consumer.received = std::chrono::steady_clock::now();

      bool mods_dirty = ((result.second && !request_props.advert.module_types.empty()) || consumer.module_types != request_props.advert.module_types);

      if (!consumer.insertAddr(addr.toString()) && !mods_dirty && !result.second && consumer.name == request_props.name)
        break;  // no change

      consumer.name = request_props.name;
      consumer.module_types = request_props.advert.module_types;

      if (callbacks_)
        callbacks_->ProducerCallback_ConsumerChanged(result.second ? EndpointChange::kAppeared : EndpointChange::kUpdated, request_props.cid, consumer);

      if (mods_dirty)
        UpdateModulesTypes();
    }
    break;

    case Message::AdvertType::kName:
    case Message::AdvertType::kSystem:
    {
      if (request_props.advert.op != Message::Op::kRequest || props_.systems.empty())
        return;

      Message::Props response;
      response.type = Message::Type::kAdvert;
      response.cid = props_.cid;
      response.name = props_.name;
      response.advert.type = request_props.advert.type;
      response.advert.op = Message::Op::kResponse;
      response.systems = props_.systems;
      if (Message(response).ToDatagram(datagram_))
        network_.Send(datagram_, addr);
    }
    break;

    default: break;
  }
}

void Producer::TickConsumers()
{
  bool mods_dirty = false;

  for (EndpointList::iterator consumer_iter = consumers_.begin(); consumer_iter != consumers_.end();)
  {
    Endpoint& consumer = consumer_iter->second;

    if (consumer.isExpired())
    {
      QUuid old_cid = consumer_iter->first;
      Endpoint old_consumer = consumer;

      consumers_.erase(consumer_iter++);

      if (!old_consumer.module_types.empty())
        mods_dirty = true;

      if (callbacks_)
        callbacks_->ProducerCallback_ConsumerChanged(EndpointChange::kExpired, old_cid, old_consumer);
    }
    else
      ++consumer_iter;
  }

  if (mods_dirty)
    UpdateModulesTypes();
}

void Producer::TickResend()
{
  if (mods_.empty() || (resend_.isValid() && resend_.elapsed() < kTransformRate))
    return;

  SendPoints(props_.systems, /*full_point_set*/ true);
  resend_.start();
}

void Producer::Log(const QString& text, QtMsgType type /*= QtInfoMsg*/)
{
  if (callbacks_)
    callbacks_->ProducerCallback_Log(LogMsg(QLatin1String("[Producer] ") + text, type));
}

void Producer::UpdateModulesTypes()
{
  ModuleTypeList new_mods;
  for (EndpointList::const_iterator consumer_iter = consumers_.begin(); consumer_iter != consumers_.end(); ++consumer_iter)
  {
    const Endpoint& consumer = consumer_iter->second;
    new_mods.insert(consumer.module_types.begin(), consumer.module_types.end());
  }

  if (mods_ == new_mods)
    return;

  mods_ = new_mods;
}

void Producer::SendPoint(const Frame& frame, const Point& send_point)
{
  if (mods_.empty())
    return;

  SystemList point;
  point[frame.system].groups[frame.group].points[frame.point] = send_point;
  SendPoints(point, /*full_point_set*/ false);
}

void Producer::SendPoints(const SystemList& send_points, bool full_point_set)
{
  if (mods_.empty() || send_points.empty())
    return;

  Message::Props props;
  props.type = Message::Type::kTransform;
  props.cid = props_.cid;
  props.name = props_.name;

  for (SystemList::const_iterator sys_iter = send_points.begin(); sys_iter != send_points.end(); ++sys_iter)
  {
    SystemNumber system_number = sys_iter->first;

    props.systems.clear();
    System& system = props.systems[system_number];
    system = sys_iter->second;

    // update points modules based on mods_
    for (GroupList::iterator group_iter = system.groups.begin(); group_iter != system.groups.end();)
    {
      PointList& points = group_iter->second.points;

      for (PointList::iterator point_iter = points.begin(); point_iter != points.end();)
      {
        Point& point = point_iter->second;

        point.modules.applyFilter(mods_);

        if (point.modules.empty())
          points.erase(point_iter++);
        else
          ++point_iter;
      }

      if (points.empty())
        system.groups.erase(group_iter++);
      else
        ++group_iter;
    }

    if (system.groups.empty())
      continue;

    system.full_point_set = full_point_set;

    if (Message(props).ToDatagram(datagram_))
      network_.Send(datagram_, QHostAddress(Network::MulticastTransformIP(system_number)));
  }
}
}  // namespace otp
