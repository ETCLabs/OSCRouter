#pragma once
#include <QtCore/QtCore>
#include <QtNetwork/QtNetwork>
#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace otp
{
typedef uint8_t SystemNumber;
typedef uint16_t GroupNumber;
typedef uint32_t PointNumber;
typedef uint8_t PriorityNumber;
typedef uint64_t TimestampNumber;
typedef uint32_t FolioNumber;
typedef uint16_t PageNumber;

constexpr uint16_t kPort = 5568;
constexpr PriorityNumber kDefaultPriority = 100;
constexpr int kAdvertRate = 10000;               // ms
constexpr int kTransformRate = 3000;             // ms
constexpr int kTransformDataLossTimeout = 7500;  // ms
constexpr int kAdvertDataLossTimeout = 30000;    // ms
constexpr SystemNumber kMinSystemNumber = 1;
constexpr SystemNumber kMaxSystemNumber = 200;
constexpr int32_t kEdgifyFixtureTypeAnthem = 1;

enum class PointChange
{
  kNone,  // received a new point, but it did not change
  kSystemAppeared,
  kGroupAppeared,
  kPointAppeared,
  kPointUpdated
};

enum class EndpointChange
{
  kAppeared,
  kExpired,
  kUpdated
};

struct Vector3
{
  int32_t x = 0;
  int32_t y = 0;
  int32_t z = 0;

  Vector3() = default;
  Vector3(int32_t vx, int32_t vy, int32_t vz)
    : x(vx)
    , y(vy)
    , z(vz)
  {
  }
  bool operator==(const Vector3& other) const { return x == other.x && y == other.y && z == other.z; }
  bool operator!=(const Vector3& other) const { return !operator==(other); }
};  // namespace otp

struct Vector3u
{
  uint32_t x = 0;
  uint32_t y = 0;
  uint32_t z = 0;

  Vector3u() = default;
  Vector3u(uint32_t vx, uint32_t vy, uint32_t vz)
    : x(vx)
    , y(vy)
    , z(vz)
  {
  }
  bool operator==(const Vector3u& other) const { return x == other.x && y == other.y && z == other.z; }
  bool operator!=(const Vector3u& other) const { return !operator==(other); }
};

struct VelAccel
{
  Vector3 vel;
  Vector3 accel;

  VelAccel() = default;
  VelAccel(const Vector3& v, const Vector3& a)
    : vel(v)
    , accel(a)
  {
  }
  bool operator==(const VelAccel& other) const { return vel == other.vel && accel == other.accel; }
  bool operator!=(const VelAccel& other) const { return !operator==(other); }
};

struct Edgify
{
  int32_t fixture_type = 0;
  int32_t version = 0;
  int32_t rdm_uid = 0;
  int32_t address = 0;
  int32_t universe = 0;
  float pan = 0;
  float tilt = 0;
  int32_t focus_equivalent_dmx = 0;
  int32_t zoom_equivalent_dmx = 0;
  int32_t focus_dmx_loopback = 0;
  int32_t zoom_dmx_loopback = 0;
  int32_t distance_measurement = 0;
  int32_t distance_uncertainty = 0;
  int32_t status = 0;

  bool operator==(const Edgify& other) const;
  bool operator!=(const Edgify& other) const { return !operator==(other); }
};

struct Frame
{
  SystemNumber system = 0;
  GroupNumber group = 0;
  PointNumber point = 0;

  Frame() = default;
  Frame(SystemNumber s, GroupNumber g, PointNumber p)
    : system(s)
    , group(g)
    , point(p)
  {
  }
  bool operator==(const Frame& other) const { return system == other.system && group == other.group && point == other.point; }
  bool operator!=(const Frame& other) const { return !operator==(other); }
  QString toString() const { return QStringLiteral("%1/%2/%3").arg(system).arg(group).arg(point); }
};

typedef std::chrono::time_point<std::chrono::steady_clock> Timepoint;

enum class ModuleType
{
  kPos = 0,
  kPosVelAccel,
  kRot,
  kRotVelAccel,
  kScale,
  kFrame,
  kEdgify,

  kCount
};

struct Version
{
  uint32_t major = 0;
  uint32_t minor = 0;
  uint32_t patch = 0;
  uint32_t build = 0;
};

Version GetVersion();

typedef std::set<ModuleType> ModuleTypeList;
typedef std::set<QString> AddrList;

QString ModuleTypeText(ModuleType module_type);
QString ModuleTypesText(const ModuleTypeList& module_types);

struct Modules
{
  std::optional<Vector3> pos;             // micrometers
  std::optional<VelAccel> pos_vel_accel;  // micrometers/sec
  std::optional<Vector3u> rot;            // millionths of a decimal degree
  std::optional<VelAccel> rot_vel_accel;  // thousandths of a decimal degree/sec
  std::optional<Vector3> scale;           // unitless millionths
  std::optional<Frame> frame;
  std::optional<Edgify> edgify;

  bool operator==(const Modules& other) const
  {
    return pos == other.pos && pos_vel_accel == other.pos_vel_accel && rot == other.rot && rot_vel_accel == other.rot_vel_accel && scale == other.scale && frame == other.frame &&
           edgify == other.edgify;
  }
  bool operator!=(const Modules& other) const { return !operator==(other); }
  bool empty() const { return !pos.has_value() && !pos_vel_accel.has_value() && !rot.has_value() && !rot_vel_accel.has_value() && !scale.has_value() && !frame.has_value() && !edgify.has_value(); }
  QString toString() const;
  void applyFilter(const ModuleTypeList& module_types);
};

struct Point
{
  PriorityNumber priority = kDefaultPriority;
  TimestampNumber timestamp = 0;
  Modules modules;
  QString name;

  QUuid cid;                                              // Consumer: owner of point based on priority/expiration
  Timepoint received = std::chrono::steady_clock::now();  // Consumer: point received for expiraton

  bool operator==(const Point& other) const { return priority == other.priority && timestamp == other.timestamp && modules == other.modules && name == other.name && cid == other.cid; }
  bool operator!=(const Point& other) const { return !operator==(other); }
  bool isExpired() const;
  QString toString() const;
};

typedef std::map<PointNumber, Point> PointList;

struct Group
{
  PointList points;
};

typedef std::map<GroupNumber, Group> GroupList;

struct System
{
  TimestampNumber timestamp = 0;
  bool full_point_set = false;
  GroupList groups;
  Timepoint received = std::chrono::steady_clock::now();  // Discovery: system recevied for expiration

  bool isExpired() const;
};

typedef std::map<SystemNumber, System> SystemList;
typedef std::set<SystemNumber> SystemNumberList;

struct Endpoint
{
  QString name;
  AddrList addrs;
  ModuleTypeList module_types;
  Timepoint received = std::chrono::steady_clock::now();

  bool isExpired() const;
  QString toString() const;
  bool insertAddr(const QString& addr) { return !addr.isEmpty() && addrs.insert(addr).second; }
};

typedef std::map<QUuid, Endpoint> EndpointList;

struct Discovered
{
  Endpoint endpoint;
  SystemList systems;
};

typedef std::map<QUuid, Discovered> DiscoveredList;

struct LogMsg
{
  QtMsgType type = QtInfoMsg;
  QString text;

  LogMsg(const QString& log_text, QtMsgType log_type = QtInfoMsg)
    : type(log_type)
    , text(log_text)
  {
  }
};

class Network
{
public:
  class Callbacks
  {
  public:
    virtual void NetworkCallback_Log(const LogMsg& msg) = 0;
  };

  class Node
  {
  public:
    Node(Network& network);
    virtual ~Node();
    virtual void Tick() = 0;
    virtual void Recv(const QHostAddress& addr, const QByteArray& datagram) = 0;

    void JoinAdvertMulticastGroup(bool b) { network_.JoinMulticastGroup(this, MulticastAdvertIP(), b); }
    void JoinSystemMulticastGroup(SystemNumber system, bool b) { network_.JoinMulticastGroup(this, MulticastTransformIP(system), b); }

  protected:
    Network& network_;
  };

  typedef std::vector<QNetworkInterface> InterfaceList;

  Network() = default;
  ~Network();

  Callbacks* GetCallbacks() const { return callbacks_; }
  void SetCallbacks(Callbacks* callbacks) { callbacks_ = callbacks; }
  void Tick(qint64 timeout = 10);
  void RegisterNode(Node* node, bool b);
  void JoinMulticastGroup(Node* node, const QString& addr, bool b);
  void Send(const QByteArray& datagram, const QHostAddress& addr);
  const InterfaceList& GetInterfaces() const { return ifaces_; }
  void SetInterfaces(const InterfaceList& ifaces);
  void NetworkChanged();
  void Log(const QString& text, QtMsgType type = QtInfoMsg);

  static QString MulticastTransformIP(SystemNumber system) { return QLatin1String("239.159.1.") + QString::number(system); }
  static QString MulticastAdvertIP() { return QLatin1String("239.159.2.1"); }
  static QString InterfaceDescription(const QNetworkInterface& iface);
  static QString GetInterfaceAddr(const QNetworkInterface& iface);

private:
  typedef std::map<QString, InterfaceList> MulticastJoinsList;
  typedef std::unordered_map<Node*, AddrList> NodeList;
  typedef std::shared_ptr<QUdpSocket> UdpSocket;
  typedef std::vector<UdpSocket> SocketList;

  Callbacks* callbacks_ = nullptr;
  UdpSocket recv_sock_;    // single recv socket for all incoming datagrams on kPort (including both multicast and unicast discovery replies)
  SocketList send_socks_;  // send multicast replies on all interfaces
  NodeList nodes_;
  MulticastJoinsList joins_;
  QByteArray datagram_;
  std::optional<QAbstractSocket::SocketError> write_error_;
  InterfaceList ifaces_;

  void UpdateMulticastJoins();
  bool DidJoin(const QString& addr, const QNetworkInterface& iface) const;
  void AddSendSockets(const InterfaceList& ifaces);
};

class Message
{
public:
  enum class Type
  {
    kUnknown,
    kTransform,
    kAdvert
  };

  enum class AdvertType
  {
    kUnknown,
    kModule,
    kName,
    kSystem
  };

  enum class Op
  {
    kRequest,
    kResponse
  };

  struct Advert
  {
    AdvertType type = AdvertType::kUnknown;
    Op op = Op::kRequest;
    ModuleTypeList module_types;
  };

  struct Props
  {
    Type type = Type::kUnknown;
    QUuid cid;
    FolioNumber folio = 0;
    PageNumber page = 0;
    PageNumber last_page = 0;
    QString name;
    Advert advert;
    SystemList systems;
  };

  Message() = default;
  Message(const Props& props);  // allow non-explicit
  const Props& GetProps() const { return props_; }
  void SetProps(const Props& props) { props_ = props; }
  bool FromDatagram(const QByteArray& datagram);
  bool ToDatagram(QByteArray& datagram) const;

  static QByteArray ToProtocolString(const QString& str);
  static QString FromProtocolString(const QByteArray& str);

private:
  Props props_;

  bool FromDatagramTransform(QDataStream& st);
  bool FromDatagramAdvert(QDataStream& st);
  bool ToDatagramTransform(QDataStream& st) const;
  bool ToDatagramTransformPoint(QDataStream& st, GroupNumber group_number, PointNumber point_number, const Point& point) const;
  bool ToDatagramTransformModule(QDataStream& st, const Modules& modules, ModuleType module_type) const;
  bool ToDatagramAdvert(QDataStream& st) const;
  bool ToDatagramAdvertModule(QDataStream& st) const;
  bool ToDatagramAdvertName(QDataStream& st) const;
  bool ToDatagramAdvertSystem(QDataStream& st) const;

  static bool WriteLength(QDataStream& st, int64_t pos);
};

class Discovery : public Network::Node
{
public:
  class Callbacks
  {
  public:
    virtual void DiscoveryCallback_ProducerChanged(EndpointChange change, const QUuid& cid, const Discovered& producer) = 0;
    virtual void DiscoveryCallback_Log(const LogMsg& msg) = 0;
  };

  enum class Mode
  {
    kSystemNumbers,
    kSystemNames,
    kAll
  };

  Discovery(Network& network, Mode mode, const QString& name, const QUuid& cid = QUuid::createUuid());

  Callbacks* GetCallbacks() const { return callbacks_; }
  void SetCallbacks(Callbacks* callbacks) { callbacks_ = callbacks; }
  const DiscoveredList& GetProducers() const { return producers_; }
  Mode GetMode() const { return mode_; }
  void SetMode(Mode mode) { mode_ = mode; }
  const QString& GetName() const { return props_.name; }
  void SetName(const QString& name);
  const QUuid& GetCID() const { return props_.cid; }
  void SetCID(const QUuid& cid);
  void Tick() override;
  void Recv(const QHostAddress& addr, const QByteArray& datagram) override;
  void Log(const QString& text, QtMsgType type = QtInfoMsg);

private:
  Mode mode_ = Mode::kSystemNumbers;
  Callbacks* callbacks_ = nullptr;
  Message::Props props_;
  QElapsedTimer advert_timer_;
  QByteArray advert_systems_;
  QByteArray advert_names_;
  DiscoveredList producers_;

  void UpdateAdvertDatagrams();
  void TickSend();
  void TickExpiry();
  void AddProducer(const QHostAddress& addr, const Message& message);
};

class Consumer : public Network::Node
{
public:
  class Callbacks
  {
  public:
    virtual void ConsumerCallback_ProducerChanged(EndpointChange change, const QUuid& cid, const Endpoint& producer) = 0;
    virtual void ConsumerCallback_PointChanged(PointChange change, const Frame& frame, const Point& point) = 0;
    virtual void ConsumerCallback_Log(const LogMsg& msg) = 0;
  };

  explicit Consumer(Network& network, const QString& name = QString(), const ModuleTypeList& module_types = {}, const QUuid& cid = QUuid::createUuid());

  Callbacks* GetCallbacks() const { return callbacks_; }
  void SetCallbacks(Callbacks* callbacks) { callbacks_ = callbacks; }
  const EndpointList& GetProducers() const { return producers_; }
  const QString& GetName() const { return props_.name; }
  void SetName(const QString& name);
  const ModuleTypeList& GetModuleTypes() const { return props_.advert.module_types; }
  void SetModuleTypes(const ModuleTypeList& module_types);
  const QUuid& GetCID() const { return props_.cid; }
  void SetCID(const QUuid& cid);
  const SystemList& GetSystems() const { return systems_; }
  void SetSystems(const SystemNumberList& systems);
  void Tick() override;
  void Recv(const QHostAddress& addr, const QByteArray& datagram) override;
  void Log(const QString& text, QtMsgType type = QtInfoMsg);

private:
  struct Advert
  {
    QElapsedTimer timer;
    QByteArray datagram;
  };

  Callbacks* callbacks_ = nullptr;
  Message::Props props_;
  Advert advert_;
  SystemList systems_;
  EndpointList producers_;

  void TickAdvert();
  void UpdateAdvertDatagram();
  void TickProducers();
  void AddProducer(const Message& message, const QHostAddress& addr);
  void MergeTransform(const Message& message);
};

class Producer : public Network::Node
{
public:
  class Callbacks
  {
  public:
    virtual void ProducerCallback_ConsumerChanged(EndpointChange change, const QUuid& cid, const Endpoint& consumer) = 0;
    virtual void ProducerCallback_Log(const LogMsg& msg) = 0;
  };

  explicit Producer(Network& network, const QString& name = QString(), const QUuid& cid = QUuid::createUuid());

  Callbacks* GetCallbacks() const { return callbacks_; }
  void SetCallbacks(Callbacks* callbacks) { callbacks_ = callbacks; }
  const EndpointList& GetConsumers() const { return consumers_; }
  const ModuleTypeList& GetModuleTypes() const { return mods_; }
  const QString& GetName() const { return props_.name; }
  void SetName(const QString& name) { props_.name = name; }
  const QUuid& GetCID() const { return props_.cid; }
  const SystemList& GetPoints() const { return props_.systems; }
  PointChange SetPoint(const Frame& frame, const Point& point);
  bool RemovePoint(const Frame& frame);
  bool RemoveAllPoints();
  void Tick() override;
  void Recv(const QHostAddress& addr, const QByteArray& datagram) override;
  void Log(const QString& text, QtMsgType type = QtInfoMsg);

private:
  Callbacks* callbacks_ = nullptr;
  EndpointList consumers_;
  ModuleTypeList mods_;  // global module types all consumers are interested in
  Message::Props props_;
  QElapsedTimer resend_;
  QByteArray datagram_;

  void TickConsumers();
  void TickResend();
  void HandleAdvert(const Message& request, const QHostAddress& addr);
  void UpdateModulesTypes();
  void SendPoint(const Frame& frame, const Point& send_point);
  void SendPoints(const SystemList& send_points, bool full_point_set);
};
}  // namespace otp
