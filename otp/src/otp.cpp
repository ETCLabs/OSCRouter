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
constexpr uint16_t kETCEdgifyModule = 7;
constexpr uint16_t kETCFixtureInfoModule = 8;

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

QString DatagramText(const QByteArray& datagram, int limit = 32)
{
  if (limit < 1 || limit > static_cast<int>(datagram.size()))
    limit = static_cast<int>(datagram.size());

  if (limit < 1)
    return QString();

  // std::string str;
  static const char hex[] = "0123456789ABCDEF";
  std::string hex_str;
  hex_str.resize(static_cast<size_t>(limit * 3));
  size_t offset = 0;
  for (int i = 0; i < limit; ++i)
  {
    char c = datagram[i];
    hex_str[offset] = ' ';
    hex_str[offset + 1] = hex[c >> 4];
    hex_str[offset + 2] = hex[c & 0x0F];
    offset += 3;
  }

  QString str = QString::fromLatin1(hex_str.c_str());

  if (limit < datagram.size())
    str += "...";

  str += QStringLiteral(" (%1 bytes)").arg(datagram.size());

  return str;
}

Version GetVersion()
{
  return {1, 0, 0, 18};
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
    case ModuleType::kETCEdgify: return QLatin1String("etcEdgify");
    case ModuleType::kETCFixtureInfo: return QLatin1String("etcFixtureInfo");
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

QString AddrListText(const AddrList& addrs)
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

  return ips;
}

bool HasSystemNumbersOnly(const SystemList& systems)
{
  for (SystemList::const_iterator sys_iter = systems.begin(); sys_iter != systems.end(); ++sys_iter)
  {
    if (!sys_iter->second.groups.empty())
      return false;
  }

  return true;
}

QString SystemListText(const SystemList& systems)
{
  QString str;

  bool system_numbers_only = HasSystemNumbersOnly(systems);
  for (SystemList::const_iterator sys_iter = systems.begin(); sys_iter != systems.end(); ++sys_iter)
  {
    SystemNumber sys_number = sys_iter->first;
    const System& sys = sys_iter->second;

    if (!str.isEmpty())
      str += QLatin1String(", ");

    if (system_numbers_only)
    {
      str += QString::number(sys_number);
      continue;
    }

    for (GroupList::const_iterator group_iter = sys.groups.begin(); group_iter != sys.groups.end(); ++group_iter)
    {
      GroupNumber group_number = group_iter->first;
      const Group& group = group_iter->second;
      if (!group.points.empty())
      {
        for (PointList::const_iterator point_iter = group.points.begin(); point_iter != group.points.end(); ++point_iter)
        {
          PointNumber point_number = point_iter->first;
          const Point& point = point_iter->second;
          str += QStringLiteral("point[%1/%2/%3](%4)").arg(sys_number).arg(group_number).arg(point_number).arg(point.toString());
        }
      }
      else
        str += QStringLiteral("group[%1/%2](empty)").arg(sys_number).arg(group_number);
    }
  }

  return str;
}

bool ETCEdgify::operator==(const ETCEdgify& other) const
{
  return fixture_type == other.fixture_type && version == other.version && rdm_uid == other.rdm_uid && address == other.address && universe == other.universe && FuzzyCompare(pan, other.pan) &&
         FuzzyCompare(tilt, other.tilt) && edge_equivalent_dmx == other.edge_equivalent_dmx && zoom_equivalent_dmx == other.zoom_equivalent_dmx && edge_dmx_loopback == other.edge_dmx_loopback &&
         zoom_dmx_loopback == other.zoom_dmx_loopback && distance_measurement == other.distance_measurement && distance_uncertainty == other.distance_uncertainty && status == other.status;
}

bool ETCFixtureInfo::operator==(const ETCFixtureInfo& other) const
{
  return fixture_mode == other.fixture_mode && footprint == other.footprint && address == other.address && universe == other.universe && data_source == other.data_source &&
         data_source_label == other.data_source_label && serial == other.serial && version_major == other.version_major && version_minor == other.version_minor &&
         version_patch == other.version_patch && version_build == other.version_build && version_flag == other.version_flag;
}

bool Modules::operator==(const Modules& other) const
{
  return pos == other.pos && pos_vel_accel == other.pos_vel_accel && rot == other.rot && rot_vel_accel == other.rot_vel_accel && scale == other.scale && frame == other.frame &&
         etcEdgify == other.etcEdgify && etcFixtureInfo == other.etcFixtureInfo;
}

bool Modules::empty() const
{
  return !pos.has_value() && !pos_vel_accel.has_value() && !rot.has_value() && !rot_vel_accel.has_value() && !scale.has_value() && !frame.has_value() && !etcEdgify.has_value() &&
         !etcFixtureInfo.has_value();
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

  if (etcEdgify.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("etcEdgify(dmx=%1/%2, dist=%3)").arg(etcEdgify->universe).arg(etcEdgify->address).arg(etcEdgify->distance_measurement);
  }

  if (etcFixtureInfo.has_value())
  {
    if (!str.isEmpty())
      str += QLatin1String(", ");

    str += QStringLiteral("etcFixtureInfo(serial=%1)").arg(etcFixtureInfo->serial);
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

  if (etcEdgify.has_value() && module_types.find(ModuleType::kETCEdgify) == module_types.end())
    etcEdgify.reset();

  if (etcFixtureInfo.has_value() && module_types.find(ModuleType::kETCFixtureInfo) == module_types.end())
    etcFixtureInfo.reset();
}

bool Modules::appendTypes(ModuleTypeList& module_types) const
{
  bool changed = (pos.has_value() && module_types.insert(ModuleType::kPos).second);
  changed |= (pos_vel_accel.has_value() && module_types.insert(ModuleType::kPosVelAccel).second);
  changed |= (rot.has_value() && module_types.insert(ModuleType::kRot).second);
  changed |= (rot_vel_accel.has_value() && module_types.insert(ModuleType::kRotVelAccel).second);
  changed |= (scale.has_value() && module_types.insert(ModuleType::kScale).second);
  changed |= (frame.has_value() && module_types.insert(ModuleType::kFrame).second);
  changed |= (etcEdgify.has_value() && module_types.insert(ModuleType::kETCEdgify).second);
  changed |= (etcFixtureInfo.has_value() && module_types.insert(ModuleType::kETCFixtureInfo).second);
  return changed;
}

bool Point::isTransformExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kTransformDataLossTimeout).count();
}

bool Point::isAdvertExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kAdvertDataLossTimeout).count();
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

bool System::isAdvertExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kAdvertDataLossTimeout).count();
}

bool Endpoint::isAdvertExpired() const
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - received).count() > std::chrono::milliseconds(kAdvertDataLossTimeout).count();
}

QString Endpoint::toString() const
{
  QString str = QStringLiteral("name(%1), ips(%2)").arg(name).arg(AddrListText(addrs));
  if (!module_types.empty())
    str += QStringLiteral(", mods(%1)").arg(ModuleTypesText(module_types));
  return str;
}

QString Message::Advert::toString() const
{
  return QStringLiteral("op(%2), mods(%3)").arg(OpName(op)).arg(ModuleTypesText(module_types));
}

bool Message::FromDatagram(const QByteArray& datagram)
{
  Clear();

  if (!HasOTPHeader(datagram))
    return false;

  QDataStream st(datagram);
  InitDataStream(st);
  st.startTransaction();
  st.skipRawData(static_cast<int>(kHeader.size()));
  if (!st.commitTransaction())
    return false;

  uint16_t type_num = 0;
  uint16_t length = 0;
  st.startTransaction();
  st >> type_num >> length;
  if (!st.commitTransaction())
    return false;

  qint64 end_pos = st.device()->pos() + length;

  uint8_t footer_options = 0;
  uint8_t footer_length = 0;
  st.startTransaction();
  st >> footer_options >> footer_length;

  QByteArray cid_buf;
  cid_buf.resize(16);
  st.readRawData(cid_buf.data(), cid_buf.size());

  uint8_t options = 0;
  uint32_t reserved = 0;
  st >> folio >> page >> last_page >> options >> reserved;

  QByteArray name_buf;
  name_buf.resize(32);
  st.readRawData(name_buf.data(), name_buf.size());
  if (!st.commitTransaction() || st.device()->pos() > end_pos)
    return false;

  cid = QUuid::fromRfc4122(cid_buf);
  name = FromProtocolString(name_buf);

  switch (type_num)
  {
    case kMessageTypeTransform:
    {
      type = Type::kTransform;
      if (!FromDatagramTransform(st, end_pos))
        return false;
    }
    break;

    case kMessageTypeAdvert:
    {
      type = Type::kAdvert;
      if (!FromDatagramAdvert(st, end_pos))
        return false;
    }
    break;

    default: return false;
  }

  return true;
}

bool Message::FromDatagramTransform(QDataStream& st, qint64 end_pos)
{
  uint16_t type_num = 0;
  uint16_t length = 0;
  st.startTransaction();
  st >> type_num >> length;
  if (!st.commitTransaction() || type_num != kPoint || st.device()->pos() > end_pos)
    return false;

  qint64 transform_end_pos = st.device()->pos() + length;

  SystemNumber system_number = 0;
  TimestampNumber timestamp = 0;
  uint8_t options = 0;
  uint32_t reserved = 0;
  st.startTransaction();
  st >> system_number >> timestamp >> options >> reserved;
  if (!st.commitTransaction() || st.device()->pos() > transform_end_pos)
    return false;

  System& system = systems[system_number];
  system.timestamp = timestamp;

  if (((options >> 7) & 0x1) != 0)
    system.full_point_set = true;

  // read all points
  while (!st.atEnd() && st.device()->pos() < transform_end_pos)
  {
    st.startTransaction();
    st >> type_num >> length;
    if (!st.commitTransaction() || st.device()->pos() > transform_end_pos)
      return false;

    if (type_num != kModule)
    {
      // skip unknown point layer
      st.startTransaction();
      st.skipRawData(length);
      if (!st.commitTransaction() || st.device()->pos() > transform_end_pos)
        return false;

      continue;
    }

    qint64 point_end_pos = st.device()->pos() + length;

    PriorityNumber priority = 0;
    GroupNumber group_number = 0;
    PointNumber point_number = 0;
    st.startTransaction();
    st >> priority >> group_number >> point_number >> timestamp >> options >> reserved;
    if (!st.commitTransaction() || st.device()->pos() > point_end_pos)
      return false;

    Point point;
    point.cid = cid;
    point.name = name;
    point.priority = priority;
    point.timestamp = timestamp;

    // read all modules
    while (!st.atEnd() && st.device()->pos() < point_end_pos)
    {
      uint16_t manufacturer_id = 0;
      st.startTransaction();
      st >> manufacturer_id >> length;
      if (!st.commitTransaction() || st.device()->pos() > point_end_pos)
        return false;

      qint64 module_end_pos = st.device()->pos() + length;

      st.startTransaction();
      st >> type_num;
      if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
        return false;

      length -= sizeof(type_num);

      switch (manufacturer_id)
      {
        case kESTAManufacturerId:
        {
          switch (type_num)
          {
            case kPosModule:
            {
              Vector3 p;
              st.startTransaction();
              st >> options >> p.x >> p.y >> p.z;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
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
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              point.modules.pos_vel_accel = va;
            }
            break;

            case kRotModule:
            {
              Vector3u r;
              st.startTransaction();
              st >> r.x >> r.y >> r.z;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              point.modules.rot = r;
            }
            break;

            case kRotVelAccelModule:
            {
              VelAccel va;
              st.startTransaction();
              st >> va.vel.x >> va.vel.y >> va.vel.z >> va.accel.x >> va.accel.y >> va.accel.z;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              point.modules.rot_vel_accel = va;
            }
            break;

            case kScaleModule:
            {
              Vector3 s;
              st.startTransaction();
              st >> s.x >> s.y >> s.z;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              point.modules.scale = s;
            }
            break;

            case kFrameModule:
            {
              Frame frame;
              st.startTransaction();
              st >> frame.system >> frame.group >> frame.point;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              point.modules.frame = frame;
            }
            break;

            default:
            {
              // skip non-standard module
              st.startTransaction();
              st.skipRawData(length);
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;
            }
            break;
          }
        }
        break;

        case kETCManufacturerId:
        {
          switch (type_num)
          {
            case kETCEdgifyModule:
            {
              ETCEdgify etcEdgify;
              uint32_t fixture_type = static_cast<uint32_t>(ETCFixtureType::kUnknown);
              st.startTransaction();
              st >> fixture_type >> etcEdgify.version >> etcEdgify.rdm_uid >> etcEdgify.address >> etcEdgify.universe >> etcEdgify.pan >> etcEdgify.tilt >> etcEdgify.edge_equivalent_dmx >>
                  etcEdgify.zoom_equivalent_dmx >> etcEdgify.edge_dmx_loopback >> etcEdgify.zoom_dmx_loopback >> etcEdgify.distance_measurement >> etcEdgify.distance_uncertainty >> etcEdgify.status;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              etcEdgify.fixture_type = static_cast<ETCFixtureType>(fixture_type);
              point.modules.etcEdgify = etcEdgify;
            }
            break;

            case kETCFixtureInfoModule:
            {
              ETCFixtureInfo etcFixtureInfo;
              uint16_t fixture_mode = static_cast<uint16_t>(ETCFixtureMode::kUnknown);
              uint16_t data_source = static_cast<uint16_t>(ETCDataSource::kUnknown);
              st.startTransaction();
              st >> fixture_mode >> etcFixtureInfo.footprint >> etcFixtureInfo.address >> etcFixtureInfo.universe >> data_source;

              QByteArray label;
              label.resize(32);
              st.readRawData(label.data(), label.size());

              st >> etcFixtureInfo.serial >> etcFixtureInfo.version_major >> etcFixtureInfo.version_minor >> etcFixtureInfo.version_patch >> etcFixtureInfo.version_build >>
                  etcFixtureInfo.version_flag;
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;

              etcFixtureInfo.fixture_mode = static_cast<ETCFixtureMode>(fixture_mode);
              etcFixtureInfo.data_source = static_cast<ETCDataSource>(data_source);
              etcFixtureInfo.data_source_label = FromProtocolString(label);
              point.modules.etcFixtureInfo = etcFixtureInfo;
            }
            break;

            default:
            {
              st.startTransaction();
              st.skipRawData(length);
              if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
                return false;
            }
            break;
          }
        }
        break;

        default:
        {
          // skip non-standard module
          st.startTransaction();
          st.skipRawData(length);
          if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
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

bool Message::FromDatagramAdvert(QDataStream& st, qint64 end_pos)
{
  uint16_t type_num = 0;
  uint16_t length = 0;
  st.startTransaction();
  st >> type_num >> length;
  if (!st.commitTransaction() || st.device()->pos() > end_pos)
    return false;

  qint64 advert_end_pos = st.device()->pos() + length;

  uint32_t reserved = 0;
  st.startTransaction();
  st >> reserved;
  if (!st.commitTransaction() || st.device()->pos() > advert_end_pos)
    return false;

  switch (type_num)
  {
    case kAdvertTypeModule:
    {
      advert.type = AdvertType::kModule;

      st.startTransaction();
      st >> type_num >> length;
      if (!st.commitTransaction() || type_num != kAdvertModuleTypeList || st.device()->pos() > advert_end_pos)
        return false;

      qint64 module_end_pos = st.device()->pos() + length;

      st.startTransaction();
      st >> reserved;
      if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
        return false;

      uint16_t manufacturer_id = 0;
      uint16_t module_number = 0;
      while (!st.atEnd() && st.device()->pos() < module_end_pos)
      {
        st.startTransaction();
        st >> manufacturer_id >> module_number;
        if (!st.commitTransaction() || st.device()->pos() > module_end_pos)
          return false;

        switch (manufacturer_id)
        {
          case kESTAManufacturerId:
          {
            switch (module_number)
            {
              case kPosModule: advert.module_types.insert(ModuleType::kPos); break;
              case kPosVelAccelModule: advert.module_types.insert(ModuleType::kPosVelAccel); break;
              case kRotModule: advert.module_types.insert(ModuleType::kRot); break;
              case kRotVelAccelModule: advert.module_types.insert(ModuleType::kRotVelAccel); break;
              case kScaleModule: advert.module_types.insert(ModuleType::kScale); break;
              case kFrameModule: advert.module_types.insert(ModuleType::kFrame); break;
              default: break;
            }
          }
          break;

          case kETCManufacturerId:
          {
            switch (module_number)
            {
              case kETCEdgifyModule: advert.module_types.insert(ModuleType::kETCEdgify); break;
              case kETCFixtureInfoModule: advert.module_types.insert(ModuleType::kETCFixtureInfo); break;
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
      advert.type = AdvertType::kName;

      uint8_t options = 0;
      st.startTransaction();
      st >> type_num >> length;
      if (!st.commitTransaction() || type_num != kAdvertModuleNameList || st.device()->pos() > advert_end_pos)
        return false;

      qint64 name_end_pos = st.device()->pos() + length;

      st.startTransaction();
      st >> options >> reserved;
      if (!st.commitTransaction() || st.device()->pos() > name_end_pos)
        return false;

      if (((options >> 7) & 0x1) == 0)
        advert.op = Op::kRequest;
      else
        advert.op = Op::kResponse;

      SystemNumber system_number = 0;
      GroupNumber group_number = 0;
      PointNumber point_number = 0;
      while (!st.atEnd() && st.device()->pos() < name_end_pos)
      {
        st.startTransaction();
        st >> system_number >> group_number >> point_number;
        QByteArray name_buf;
        name_buf.resize(32);
        st.readRawData(name_buf.data(), name_buf.size());
        if (!st.commitTransaction() || st.device()->pos() > name_end_pos)
          return false;

        systems[system_number].groups[group_number].points[point_number].name = FromProtocolString(name_buf);
      }
    }
    break;

    case kAdvertTypeSystem:
    {
      advert.type = AdvertType::kSystem;

      st.startTransaction();
      st >> type_num >> length;
      if (!st.commitTransaction() || type_num != kAdvertModuleSystemList || st.device()->pos() > advert_end_pos)
        return false;

      qint64 system_end_pos = st.device()->pos() + length;

      uint8_t options = 0;
      st.startTransaction();
      st >> options >> reserved;
      if (!st.commitTransaction() || st.device()->pos() > system_end_pos)
        return false;

      if (((options >> 7) & 0x1) == 0)
        advert.op = Op::kRequest;
      else
        advert.op = Op::kResponse;

      SystemNumber system_number = 0;
      while (!st.atEnd() && st.device()->pos() < system_end_pos)
      {
        st.startTransaction();
        st >> system_number;
        if (!st.commitTransaction() || st.device()->pos() > system_end_pos)
          return false;

        systems.insert(std::make_pair(system_number, System()));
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
  switch (type)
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

  QByteArray raw = cid.toRfc4122();
  st.writeRawData(raw.data(), raw.size());

  uint8_t options = 0;
  uint32_t reserved = 0;
  st << folio << page << last_page << options << reserved;

  raw = ToProtocolString(name);
  st.writeRawData(raw.data(), raw.size());

  switch (type)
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
  const SystemList::const_iterator system_iter = systems.begin();
  if (system_iter == systems.end())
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

    case ModuleType::kETCEdgify:
    {
      if (!modules.etcEdgify.has_value())
        return true;

      st << kETCManufacturerId;
      length_pos = st.device()->pos();
      uint32_t fixture_type = static_cast<uint32_t>(modules.etcEdgify->fixture_type);
      st << length_placeholder << kETCEdgifyModule << fixture_type << modules.etcEdgify->version << modules.etcEdgify->rdm_uid << modules.etcEdgify->address << modules.etcEdgify->universe
         << modules.etcEdgify->pan << modules.etcEdgify->tilt << modules.etcEdgify->edge_equivalent_dmx << modules.etcEdgify->zoom_equivalent_dmx << modules.etcEdgify->edge_dmx_loopback
         << modules.etcEdgify->zoom_dmx_loopback << modules.etcEdgify->distance_measurement << modules.etcEdgify->distance_uncertainty << modules.etcEdgify->status;
    }
    break;

    case ModuleType::kETCFixtureInfo:
    {
      if (!modules.etcFixtureInfo.has_value())
        return true;

      st << kETCManufacturerId;
      length_pos = st.device()->pos();
      uint16_t fixture_mode = static_cast<uint16_t>(modules.etcFixtureInfo->fixture_mode);
      uint16_t data_source = static_cast<uint16_t>(modules.etcFixtureInfo->data_source);
      st << length_placeholder << kETCFixtureInfoModule << fixture_mode << modules.etcFixtureInfo->footprint << modules.etcFixtureInfo->address << modules.etcFixtureInfo->universe << data_source;

      QByteArray raw = ToProtocolString(modules.etcFixtureInfo->data_source_label);
      st.writeRawData(raw.data(), raw.size());

      st << modules.etcFixtureInfo->serial << modules.etcFixtureInfo->version_major << modules.etcFixtureInfo->version_minor << modules.etcFixtureInfo->version_patch
         << modules.etcFixtureInfo->version_build << modules.etcFixtureInfo->version_flag;
    }
    break;

    default: return true;
  }

  return WriteLength(st, length_pos);
}

bool Message::ToDatagramAdvert(QDataStream& st) const
{
  switch (advert.type)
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

  switch (advert.type)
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
  for (ModuleTypeList::const_iterator i = advert.module_types.begin(); i != advert.module_types.end(); ++i)
  {
    switch (*i)
    {
      case ModuleType::kPos: st << kESTAManufacturerId << kPosModule; break;
      case ModuleType::kPosVelAccel: st << kESTAManufacturerId << kPosVelAccelModule; break;
      case ModuleType::kRot: st << kESTAManufacturerId << kRotModule; break;
      case ModuleType::kRotVelAccel: st << kESTAManufacturerId << kRotVelAccelModule; break;
      case ModuleType::kScale: st << kESTAManufacturerId << kScaleModule; break;
      case ModuleType::kFrame: st << kESTAManufacturerId << kFrameModule; break;
      case ModuleType::kETCEdgify: st << kETCManufacturerId << kETCEdgifyModule; break;
      case ModuleType::kETCFixtureInfo: st << kETCManufacturerId << kETCFixtureInfoModule; break;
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
  if (advert.op == Op::kResponse)
    options = 0x1 << 7;
  uint32_t reserved = 0;
  st << length_placeholder << options << reserved;

  for (SystemList::const_iterator system_iter = systems.begin(); system_iter != systems.end(); ++system_iter)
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

        st << system_number << group_number << point_number;

        QByteArray raw = ToProtocolString(point.name);
        st.writeRawData(raw.data(), raw.size());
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
  if (advert.op == Op::kResponse)
    options = 0x1 << 7;
  uint32_t reserved = 0;
  st << length_placeholder << options << reserved;

  for (SystemList::const_iterator i = systems.begin(); i != systems.end(); ++i)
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

bool Message::HasOTPHeader(const QByteArray& datagram)
{
  return datagram.startsWith(QByteArray::fromRawData(kHeader.data(), static_cast<int>(kHeader.size())));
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

    int old_size = static_cast<int>(chopped.size());
    chopped.chop(1);
    if (chopped.size() >= old_size)
    {
      // chop failed, prevent infinite loop
      utf8.clear();
      break;
    }
  }

  // null terminator padding
  int size = static_cast<int>(utf8.size());
  utf8.resize(kMaxLength + 1);
  for (; size < utf8.size(); ++size)
    utf8[size] = 0;

  return utf8;
}

void Message::Increment(SequenceList& seqs)
{
  Sequence& seq = seqs[cid];

  switch (type)
  {
    case Type::kTransform:
    {
      if (systems.empty())
        break;

      SystemNumber system_number = systems.begin()->first;
      folio = seq.transform[system_number].folio++;
    }
    break;

    case Type::kAdvert:
    {
      switch (advert.type)
      {
        case AdvertType::kModule: folio = seq.advert_module.folio++; return;
        case AdvertType::kName: folio = seq.advert_name.folio++; return;
        case AdvertType::kSystem: folio = seq.advert_system.folio++; return;
        default: break;
      }
    }
    break;

    default: break;
  }
}

bool Message::Validate(SequenceList& seqs) const
{
  SeqTime* sq = nullptr;

  switch (type)
  {
    case Type::kTransform:
    {
      if (systems.empty())
        break;

      SystemNumber system_number = systems.begin()->first;
      sq = &seqs[cid].transform[system_number];
    }
    break;

    case Type::kAdvert:
    {
      switch (advert.type)
      {
        case AdvertType::kModule: sq = &seqs[cid].advert_module; break;
        case AdvertType::kName: sq = &seqs[cid].advert_name; break;
        case AdvertType::kSystem: sq = &seqs[cid].advert_system; break;
        default: break;
      }
    }
    break;

    default: break;
  }

  if (sq)
  {
    if (sq->timer.isValid() && (folio < sq->folio || (folio == sq->folio && page == sq->page)) && sq->timer.elapsed() < kTransformDataLossTimeout)
    {
      // conditions
      // 1. we have seen this sequence number before
      // 2. the sequence number is lower than the last received (old) OR equal to last received and same page (duplicate)
      // 3. it is within the data loss timeout (handles case where producer reboots with same cid but fresh sequence numbers, or sequence number rolls over)
      return false;
    }

    sq->folio = folio;
    sq->page = page;
    sq->timer.start();
  }

  return true;
}

QString Message::toString() const
{
  QString str;

  switch (type)
  {
    case Type::kAdvert: str = QStringLiteral("type(%1/%2)").arg(TypeName(type)).arg(AdvertTypeName(advert.type)); break;
    default: str = QStringLiteral("type(%1)").arg(TypeName(type)); break;
  }

  str += QStringLiteral("cid(%2), folio(%3), name(%4), systems(%5)").arg(cid.toString(QUuid::WithoutBraces)).arg(folio).arg(name).arg(SystemListText(systems));

  switch (type)
  {
    case Type::kAdvert: str += QLatin1String(", ") + advert.toString(); break;
    default: break;
  }

  return str;
}

QString Message::FromProtocolString(const QByteArray& str)
{
  return QString::fromUtf8(str.constData());
}

QString Message::TypeName(Type type)
{
  switch (type)
  {
    case Type::kUnknown: return QLatin1String("Unknown");
    case Type::kTransform: return QLatin1String("Transform");
    case Type::kAdvert: return QLatin1String("Advert");
    default: break;
  }

  return QStringLiteral("Unrecognized(%1)").arg(static_cast<int>(type));
}

QString Message::AdvertTypeName(AdvertType type)
{
  switch (type)
  {
    case AdvertType::kUnknown: return QLatin1String("Unknown");
    case AdvertType::kModule: return QLatin1String("Module");
    case AdvertType::kName: return QLatin1String("Name");
    case AdvertType::kSystem: return QLatin1String("System");
  }

  return QStringLiteral("Unrecognized(%1)").arg(static_cast<int>(type));
}

QString Message::OpName(Op op)
{
  switch (op)
  {
    case Op::kRequest: return QLatin1String("Request");
    case Op::kResponse: return QLatin1String("Response");
  }

  return QStringLiteral("Unrecognized(%1)").arg(static_cast<int>(op));
}

Network::Node::Node(const QString& name, Network& parent)
  : name_(name)
  , network_(parent)
{
  network_.RegisterNode(this, true);
}

Network::Node::~Node()
{
  network_.RegisterNode(this, false);
}

bool Network::Retry::retry()
{
  if (!timer.isValid())
  {
    attempt = 0;
    timer.start();
    return false;
  }

  qint64 wait_period = std::pow(2, attempt) * 1000;
  if (timer.elapsed() < wait_period)
    return false;

  constexpr int kMaxWaitPeriod = 5;
  attempt = std::min(attempt + 1, kMaxWaitPeriod);
  timer.start();
  return true;
}

Network::~Network()
{
  Log(QLatin1String("shutdown, updating multicast joins..."));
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

    // attempt to heal recv_sock_
    if (recv_sock_->state() != QUdpSocket::BoundState && recv_retry_.retry())
    {
      Log(QStringLiteral("recv socket reconnect attempt %1, updating multicast joins...").arg(recv_retry_.getAttempt()));
      UpdateMulticastJoins();
    }

    if (!recv_sock_ || recv_sock_->state() != QUdpSocket::BoundState)
      break;  // no bound socket

    qint64 size = recv_sock_->pendingDatagramSize();
    if (size < 1)
      break;  // nothing to read

    recv_datagram_.resize(size);
    QHostAddress addr;
    qint64 size_read = recv_sock_->readDatagram(recv_datagram_.data(), recv_datagram_.size(), &addr);
    if (size_read < 1)
      break;  // nothing read

    recv_datagram_.resize(size_read);

    Recv(addr, recv_datagram_);

  } while (timer.elapsed() < timeout);

  for (NodeList::const_iterator i = nodes_.begin(); i != nodes_.end(); ++i)
    i->first->Tick();
}

void Network::Recv(const QHostAddress& addr, const QByteArray& datagram)
{
  Message message;
  if (!message.FromDatagram(datagram))
  {
    if (options_.log_recv)
      Log(QStringLiteral("recv(%1) %2").arg(addr.toString()).arg(DatagramText(datagram)), QtDebugMsg);

    return;  // unrecognized message
  }

  bool drop = !message.Validate(recv_seqs_) && options_.drop_out_of_sequence;

  if (options_.log_recv)
  {
    if (drop)
      Log(QLatin1String("drop(%1) %2").arg(addr.toString()).arg(message.toString()), QtDebugMsg);
    else
      Log(QLatin1String("recv(%1) %2").arg(addr.toString()).arg(message.toString()), QtDebugMsg);
  }

  if (drop)
    return;

  for (NodeList::const_iterator i = nodes_.begin(); i != nodes_.end(); ++i)
    i->first->Recv(addr, message);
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
  if (had_subs)
    Log(QLatin1String("removing node ") + node->GetNodeName() + QLatin1String(": ") + AddrListText(i->second) + QLatin1String(", updating multicast joins..."));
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
    {
      Log(node->GetNodeName() + QLatin1String(" subscribed to ") + addr + QLatin1String(", updating multicast joins..."));
      UpdateMulticastJoins();
    }
  }
  else if (subs.erase(addr) != 0)
  {
    Log(node->GetNodeName() + QLatin1String(" unsubscribed from ") + addr + QLatin1String(", updating multicast joins..."));
    UpdateMulticastJoins();
  }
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
      if (!iface.flags().testFlag(QNetworkInterface::IsUp) || !iface.flags().testFlag(QNetworkInterface::IsRunning) || !iface.flags().testFlag(QNetworkInterface::CanMulticast))
        continue;

      if (recv_sock_->state() != QUdpSocket::BoundState)
      {
        if (recv_sock_->bind(QHostAddress::AnyIPv4, kPort, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint))
        {
          recv_retry_.reset();
          Log(QStringLiteral("recv socket bound to port %1").arg(kPort));
        }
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

void Network::Send(Message& message, const QHostAddress& addr)
{
  message.Increment(send_seqs_);

  if (!message.ToDatagram(send_datagram_))
    return;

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
          if (iface.flags().testFlag(QNetworkInterface::IsUp) && iface.flags().testFlag(QNetworkInterface::IsRunning) && iface.flags().testFlag(QNetworkInterface::CanMulticast))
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
      const BoundSocket& bound = *i;
      if (bound.sock->writeDatagram(send_datagram_, addr, kPort) >= 0)
      {
        sent_at_least_once = true;

        if (options_.log_send)
          Log(QStringLiteral("send(%1 -> %2) %3").arg(bound.addr).arg(addr.toString()).arg(message.toString()), QtDebugMsg);
      }
    }

    if (sent_at_least_once)
      return;
  }

  // unicast or failed to send multicast on at least one interface, so let OS try
  QUdpSocket sock;
  if (sock.writeDatagram(send_datagram_, addr, kPort) >= 0)
  {
    write_error_.reset();

    if (options_.log_send)
      Log(QStringLiteral("send(%1) %2").arg(addr.toString()).arg(message.toString()), QtDebugMsg);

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
        BoundSocket bound;
        bound.addr = entry_addr.toString();
        bound.sock = std::make_shared<QUdpSocket>();
        if (bound.sock->bind(entry_addr))
        {
          Log(QStringLiteral("send socket bound to interface %1").arg(entry_addr.toString()));
          bound.sock->setMulticastInterface(iface);
        }
        else
          Log(QStringLiteral("send socket bind failed on interface %1").arg(entry_addr.toString()), QtCriticalMsg);

        send_socks_.push_back(bound);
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
  Log(QLatin1String("network change detected, updating multicast joins..."));
  UpdateMulticastJoins();
  send_socks_.clear();
}

void Network::Log(const QString& text, QtMsgType type /*= QtInfoMsg*/)
{
  if (callbacks_)
    callbacks_->NetworkCallback_Log(LogMsg(QLatin1String("[Network ] ") + text, type));
}

void Network::LogState()
{
  QString text;
  if (recv_sock_)
    QDebug(&text).verbosity(QDebug::MaximumVerbosity).noquote() << recv_sock_->state() << recv_sock_->localAddress() << ":" << recv_sock_->localPort();
  Log(QLatin1String("recv socket: ") + text);

  for (size_t i = 0; i < send_socks_.size(); ++i)
  {
    const BoundSocket& s = send_socks_[i];
    text.clear();
    QDebug(&text).verbosity(QDebug::MaximumVerbosity).noquote() << s.sock->state() << s.sock->localAddress() << ":" << s.sock->localPort();
    Log(QStringLiteral("send socket[%1]: ").arg(i) + text);
  }

  size_t index = 0;
  for (NodeList::const_iterator i = nodes_.begin(); i != nodes_.end(); ++i, ++index)
    Log(i->first->GetNodeName() + QLatin1String(" multicast groups: ") + AddrListText(i->second));

  for (MulticastJoinsList::const_iterator join_iter = joins_.begin(); join_iter != joins_.end(); ++join_iter)
    Log(join_iter->first + QLatin1String(" multicast joins: ") + InterfaceListDescription(join_iter->second));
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

QString Network::InterfaceListDescription(const InterfaceList& ifaces)
{
  QString desc;

  for (const QNetworkInterface& iface : ifaces)
  {
    QString text = InterfaceDescription(iface);
    if (!desc.isEmpty())
      desc += QLatin1String(", ");
    desc += text;
  }

  return desc;
}

Discovery::Discovery(Network& network, Mode mode, const QString& name, const QUuid& cid /*= QUuid::createUuid()*/)
  : Node(QLatin1String("Discovery"), network)
  , mode_(mode)
{
  props_.type = otp::Message::Type::kAdvert;
  props_.name = name;
  props_.cid = cid;
  JoinAdvertMulticastGroup(true);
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

  if (mode_ == Mode::kSystemNumbers || mode_ == Mode::kAll)
  {
    props_.advert.type = otp::Message::AdvertType::kSystem;
    network_.Send(props_, haddr);
  }

  if (mode_ == Mode::kSystemNames || mode_ == Mode::kAll)
  {
    props_.advert.type = otp::Message::AdvertType::kName;
    network_.Send(props_, haddr);
  }

  advert_timer_.start();
}

void Discovery::Recv(const QHostAddress& addr, const Message& message)
{
  if (message.type != Message::Type::kAdvert || message.advert.op != Message::Op::kResponse)
    return;

  switch (message.advert.type)
  {
    case Message::AdvertType::kName:
    case Message::AdvertType::kSystem: AddProducer(addr, message); break;
    default: break;
  }
}

void Discovery::TickExpiry()
{
  for (DiscoveredList::iterator producer_iter = producers_.begin(); producer_iter != producers_.end();)
  {
    // did entire producer expire?
    QUuid cid = producer_iter->first;
    Discovered& producer = producer_iter->second;
    if (producer.endpoint.isAdvertExpired())
    {
      // yes, remove
      Discovered copy = producer;
      producers_.erase(producer_iter++);
      if (callbacks_)
        callbacks_->DiscoveryCallback_ProducerChanged(Change::kExpired, cid, copy);
      continue;
    }

    // check producer's systems
    bool dirty = false;
    for (SystemList::iterator sys_iter = producer.systems.begin(); sys_iter != producer.systems.end();)
    {
      // did entire system expire?
      System& system = sys_iter->second;
      if (system.isAdvertExpired())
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
          if (point.isAdvertExpired())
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
        callbacks_->DiscoveryCallback_ProducerChanged(Change::kExpired, cid, copy);
      continue;
    }

    if (dirty)
    {
      if (callbacks_)
        callbacks_->DiscoveryCallback_ProducerChanged(Change::kUpdated, cid, producer);
    }

    ++producer_iter;
  }
}

void Discovery::AddProducer(const QHostAddress& addr, const Message& message)
{
  // NOTE: only *adding* producer points here, incase the producer has more points than fit in a single Message.  Rely on expiry to remove stale points.

  if (message.systems.empty())
    return;  // ignore empty systems, out of spec

  const QUuid& cid = message.cid;
  Timepoint now = std::chrono::steady_clock::now();
  QString ip = addr.toString();

  // does this producer exists?
  DiscoveredList::iterator producer_iter = producers_.find(cid);
  if (producer_iter == producers_.end())
  {
    // nope, brand new producer discovered
    Discovered producer;
    producer.endpoint.name = message.name;
    producer.endpoint.insertAddr(ip);
    producer.endpoint.received = now;
    producer.systems = message.systems;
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
      callbacks_->DiscoveryCallback_ProducerChanged(Change::kAppeared, cid, producer);

    return;
  }

  // existing producer, did it change?
  bool dirty = false;
  Discovered& producer = producer_iter->second;
  producer.endpoint.received = now;

  if (producer.endpoint.name != message.name)
  {
    producer.endpoint.name = message.name;
    dirty = true;
  }

  if (producer.endpoint.insertAddr(ip))
    dirty = true;

  for (SystemList::const_iterator incoming_sys_iter = message.systems.begin(); incoming_sys_iter != message.systems.end(); ++incoming_sys_iter)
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

  if (callbacks_)
    callbacks_->DiscoveryCallback_ProducerChanged(dirty ? Change::kUpdated : Change::kUnchanged, cid, producer);
}

void Discovery::Log(const QString& text, QtMsgType type /*= QtInfoMsg*/)
{
  if (callbacks_)
    callbacks_->DiscoveryCallback_Log(LogMsg(QLatin1String("[Discover] ") + text, type));
}

void Discovery::LogState()
{
  size_t index = 0;
  for (DiscoveredList::const_iterator i = producers_.begin(); i != producers_.end(); ++i, ++index)
    Log(QStringLiteral("producer[%1]: ").arg(i->first.toString(QUuid::WithoutBraces)) + i->second.endpoint.toString() + QLatin1String(" systems: ") + SystemListText(i->second.systems));
}

Consumer::Consumer(Network& network, const QString& name /*= QString()*/, const ModuleTypeList& module_types /*= {}*/, const QUuid& cid /*= QUuid::createUuid()*/)
  : Node(QLatin1String("Consumer"), network)
{
  props_.type = otp::Message::Type::kAdvert;
  props_.advert.type = otp::Message::AdvertType::kModule;
  props_.name = name;
  props_.advert.module_types = module_types;
  props_.cid = cid;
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
  TickPoints();
}

void Consumer::TickAdvert()
{
  if (systems_.empty() || (advert_timer_.isValid() && advert_timer_.elapsed() < kAdvertRate))
    return;

  network_.Send(props_, QHostAddress(Network::MulticastAdvertIP()));
  advert_timer_.start();
}

void Consumer::TickProducers()
{
  for (EndpointList::iterator prod_iter = producers_.begin(); prod_iter != producers_.end();)
  {
    Endpoint& producer = prod_iter->second;

    if (producer.isAdvertExpired())
    {
      QUuid cid = prod_iter->first;
      Endpoint copy = producer;
      producers_.erase(prod_iter++);
      if (callbacks_)
        callbacks_->ConsumerCallback_ProducerChanged(Change::kExpired, cid, copy);
    }
    else
      ++prod_iter;
  }
}

void Consumer::TickPoints()
{
  Frame frame;
  for (SystemList::iterator sys_iter = systems_.begin(); sys_iter != systems_.end(); ++sys_iter)
  {
    frame.system = sys_iter->first;
    GroupList& groups = sys_iter->second.groups;
    for (GroupList::iterator group_iter = groups.begin(); group_iter != groups.end(); ++group_iter)
    {
      frame.group = group_iter->first;
      PointList& points = group_iter->second.points;
      for (PointList::iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
      {
        Point& point = point_iter->second;
        if (point.expired || !point.isTransformExpired())
          continue;

        frame.point = point_iter->first;
        point.expired = true;
        if (callbacks_)
          callbacks_->ConsumerCallback_PointChanged(Change::kExpired, frame, point);
      }
    }
  }
}

void Consumer::Recv(const QHostAddress& addr, const Message& message)
{
  AddProducer(message, addr);
  MergeTransform(message);
}

void Consumer::AddProducer(const Message& message, const QHostAddress& addr)
{
  if (message.type != Message::Type::kTransform)
    return;

  std::pair<EndpointList::iterator, bool> result = producers_.insert(std::make_pair(message.cid, Endpoint()));
  Change change = result.second ? Change::kAppeared : Change::kUnchanged;

  Endpoint& producer = result.first->second;
  producer.received = std::chrono::steady_clock::now();

  if (producer.insertAddr(addr.toString()))
  {
    if (change == Change::kUnchanged)
      change = Change::kUpdated;
  }

  if (producer.name != message.name)
  {
    producer.name = message.name;
    if (change == Change::kUnchanged)
      change = Change::kUpdated;
  }

  // module types
  const SystemList& systems = message.systems;
  for (SystemList::const_iterator system_iter = systems.begin(); system_iter != systems.end(); ++system_iter)
  {
    const GroupList& groups = system_iter->second.groups;
    for (GroupList::const_iterator group_iter = groups.begin(); group_iter != groups.end(); ++group_iter)
    {
      const PointList& points = group_iter->second.points;
      for (PointList::const_iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
      {
        const Point& point = point_iter->second;
        if (point.modules.appendTypes(producer.module_types) && change == Change::kUnchanged)
          change = Change::kUpdated;
      }
    }
  }

  if (callbacks_)
    callbacks_->ConsumerCallback_ProducerChanged(change, message.cid, producer);
}

void Consumer::MergeTransform(const Message& message)
{
  if (message.type != Message::Type::kTransform)
    return;

  const SystemList& new_systems = message.systems;
  for (SystemList::const_iterator new_system_iter = new_systems.begin(); new_system_iter != new_systems.end(); ++new_system_iter)
  {
    Frame frame;
    frame.system = new_system_iter->first;

    SystemList::iterator existing_system_iter = systems_.find(frame.system);
    if (existing_system_iter == systems_.end())
      continue;  // no such system

    Timepoint now = std::chrono::steady_clock::now();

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
        existing_group_iter = existing_groups.insert(std::make_pair(frame.group, new_group)).first;
        existing_system.timestamp = new_system.timestamp;

        PointList& points = existing_group_iter->second.points;
        for (PointList::iterator point_iter = points.begin(); point_iter != points.end(); ++point_iter)
        {
          Point& point = point_iter->second;
          point.received = now;
          point.expired = false;

          if (callbacks_)
          {
            frame.point = point_iter->first;
            callbacks_->ConsumerCallback_PointChanged(Change::kAppeared, frame, point);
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
            existing_point_iter = existing_points.insert(std::make_pair(frame.point, new_point)).first;
            existing_system.timestamp = new_system.timestamp;

            Point& point = existing_point_iter->second;
            point.received = now;
            point.expired = false;

            if (callbacks_)
              callbacks_->ConsumerCallback_PointChanged(Change::kAppeared, frame, new_point);
          }
          else
          {
            Point& existing_point = existing_point_iter->second;
            Change change = existing_point.expired ? Change::kAppeared : Change::kUnchanged;

            if (new_point.priority >= existing_point.priority || existing_point.isTransformExpired())
            {
              // udpate point
              if (!existing_point.equals(new_point))
              {
                existing_point = new_point;

                if (change == Change::kUnchanged)
                  change = Change::kUpdated;
              }
            }

            existing_point.received = now;
            existing_point.expired = false;
            existing_system.timestamp = new_system.timestamp;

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

void Consumer::LogState()
{
  Log(QLatin1String("systems: ") + SystemListText(systems_));

  for (EndpointList::const_iterator i = producers_.begin(); i != producers_.end(); ++i)
    Log(QStringLiteral("producer[%1]: ").arg(i->first.toString(QUuid::WithoutBraces)) + i->second.toString());
}

Producer::Producer(Network& network, const QString& name /*= QString()*/, const QUuid& cid /*= QUuid::createUuid()*/)
  : Node(QLatin1String("Producer"), network)
{
  props_.name = name;
  props_.cid = cid;
}

Change Producer::SetPoint(const Frame& frame, const Point& point)
{
  SystemList& systems = props_.systems;
  bool had_systems = !systems.empty();

  Change change = Change::kUnchanged;
  SystemList::iterator system_iter = systems.find(frame.system);
  if (system_iter == systems.end())
  {
    systems[frame.system].groups[frame.group].points[frame.point] = point;
    change = Change::kAppeared;
  }
  else
  {
    GroupList& groups = system_iter->second.groups;
    GroupList::iterator group_iter = groups.find(frame.group);
    if (group_iter == groups.end())
    {
      groups[frame.group].points[frame.point] = point;
      change = Change::kAppeared;
    }
    else
    {
      PointList& points = group_iter->second.points;
      PointList::iterator point_iter = points.find(frame.point);
      if (point_iter == points.end())
      {
        points[frame.point] = point;
        change = Change::kAppeared;
      }
      else
      {
        Point& existing_point = point_iter->second;
        if (!existing_point.equals(point))
        {
          existing_point = point;
          change = Change::kUpdated;
        }
      }
    }
  }

  if (!had_systems && !systems.empty())
    JoinAdvertMulticastGroup(true);

  if (change != Change::kUnchanged)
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

void Producer::Recv(const QHostAddress& addr, const Message& message)
{
  HandleAdvert(message, addr);
}

void Producer::HandleAdvert(const Message& request, const QHostAddress& addr)
{
  if (request.type != Message::Type::kAdvert)
    return;

  switch (request.advert.type)
  {
    case Message::AdvertType::kModule:
    {
      std::pair<EndpointList::iterator, bool> result = consumers_.insert(std::make_pair(request.cid, Endpoint()));
      Change change = result.second ? Change::kAppeared : Change::kUnchanged;

      Endpoint& consumer = result.first->second;
      consumer.received = std::chrono::steady_clock::now();

      bool mods_dirty = consumer.module_types != request.advert.module_types;
      if (mods_dirty)
      {
        consumer.module_types = request.advert.module_types;

        if (change == Change::kUnchanged)
          change = Change::kUpdated;
      }

      if (consumer.insertAddr(addr.toString()))
      {
        if (change == Change::kUnchanged)
          change = Change::kUpdated;
      }

      if (consumer.name != request.name)
      {
        consumer.name == request.name;

        if (change == Change::kUnchanged)
          change = Change::kUpdated;
      }

      if (callbacks_)
        callbacks_->ProducerCallback_ConsumerChanged(change, request.cid, consumer);

      if (mods_dirty || (result.second && !request.advert.module_types.empty()))
        UpdateModulesTypes();
    }
    break;

    case Message::AdvertType::kName:
    case Message::AdvertType::kSystem:
    {
      if (request.advert.op != Message::Op::kRequest || props_.systems.empty())
        return;

      Message response;
      response.type = Message::Type::kAdvert;
      response.cid = props_.cid;
      response.name = props_.name;
      response.advert.type = request.advert.type;
      response.advert.op = Message::Op::kResponse;
      response.systems = props_.systems;
      network_.Send(response, addr);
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

    if (consumer.isAdvertExpired())
    {
      QUuid old_cid = consumer_iter->first;
      Endpoint old_consumer = consumer;

      consumers_.erase(consumer_iter++);

      if (!old_consumer.module_types.empty())
        mods_dirty = true;

      if (callbacks_)
        callbacks_->ProducerCallback_ConsumerChanged(Change::kExpired, old_cid, old_consumer);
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

void Producer::LogState()
{
  Log(QLatin1String("modules: ") + ModuleTypesText(mods_));

  for (EndpointList::const_iterator i = consumers_.begin(); i != consumers_.end(); ++i)
    Log(QStringLiteral("consumer[%1]: ").arg(i->first.toString(QUuid::WithoutBraces)) + i->second.toString());
}

void Producer::UpdateModulesTypes()
{
  mods_.clear();
  for (EndpointList::const_iterator consumer_iter = consumers_.begin(); consumer_iter != consumers_.end(); ++consumer_iter)
  {
    const Endpoint& consumer = consumer_iter->second;
    mods_.insert(consumer.module_types.begin(), consumer.module_types.end());
  }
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

  Message message;
  message.type = Message::Type::kTransform;
  message.cid = props_.cid;
  message.name = props_.name;

  for (SystemList::const_iterator sys_iter = send_points.begin(); sys_iter != send_points.end(); ++sys_iter)
  {
    SystemNumber system_number = sys_iter->first;

    message.systems.clear();
    System& system = message.systems[system_number];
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

    network_.Send(message, QHostAddress(Network::MulticastTransformIP(system_number)));
  }
}
}  // namespace otp
