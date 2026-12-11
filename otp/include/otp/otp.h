#pragma once
#include <QtCore/QtCore>
#include <QtNetwork/QtNetwork>
#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <unordered_map>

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

enum class Change
{
  kAppeared,
  kExpired,
  kUpdated,
  kUnchanged  // received a point, but only the received time changed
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

enum class ETCFixtureType
{
  kUnknown = 0,
  kAnthem
};

enum class ETCFixtureMode
{
  kUnknown = 0,
  kRGB,
  kDirect,
  kEnhanced,
  kHSIC,
  kCompact
};

enum class ETCDataSource
{
  kUnknown = 0,
  kInternal,
  kDMX,
  ksACN,
  kArtNet,
  kMultiverse
};

struct ETCEdgify
{
  ETCFixtureType fixture_type = ETCFixtureType::kUnknown;
  uint32_t version = 0;
  uint64_t rdm_uid = 0;
  uint16_t address = 0;
  uint16_t universe = 0;
  float pan = 0;
  float tilt = 0;
  uint16_t edge_equivalent_dmx = 0;
  uint16_t zoom_equivalent_dmx = 0;
  uint16_t edge_dmx_loopback = 0;
  uint16_t zoom_dmx_loopback = 0;
  uint32_t distance_measurement = 0;  // cm
  uint32_t distance_uncertainty = 0;  // cm
  uint32_t status = 0;

  bool operator==(const ETCEdgify& other) const;
  bool operator!=(const ETCEdgify& other) const { return !operator==(other); }
};

struct ETCFixtureInfo
{
  ETCFixtureMode fixture_mode = ETCFixtureMode::kUnknown;
  uint16_t footprint = 0;
  uint16_t address = 0;
  uint16_t universe = 0;
  ETCDataSource data_source = ETCDataSource::kUnknown;
  QString data_source_label;
  uint32_t serial = 0;
  uint8_t version_major = 0;
  uint8_t version_minor = 0;
  uint8_t version_patch = 0;
  uint16_t version_build = 0;
  uint8_t version_flag = 0;

  bool operator==(const ETCFixtureInfo& other) const;
  bool operator!=(const ETCFixtureInfo& other) const { return !operator==(other); }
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
  // Standard
  kPos = 0,
  kPosVelAccel,
  kRot,
  kRotVelAccel,
  kScale,
  kFrame,

  // ETC
  kETCEdgify,
  kETCFixtureInfo,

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
QString AddrListText(const AddrList& addrs);

struct Modules
{
  std::optional<Vector3> pos;             // micrometers
  std::optional<VelAccel> pos_vel_accel;  // micrometers/sec
  std::optional<Vector3u> rot;            // millionths of a decimal degree
  std::optional<VelAccel> rot_vel_accel;  // thousandths of a decimal degree/sec
  std::optional<Vector3> scale;           // unitless millionths
  std::optional<Frame> frame;
  std::optional<ETCEdgify> etcEdgify;
  std::optional<ETCFixtureInfo> etcFixtureInfo;

  bool operator==(const Modules& other) const;
  bool operator!=(const Modules& other) const { return !operator==(other); }
  bool empty() const;
  QString toString() const;
  void applyFilter(const ModuleTypeList& module_types);
  bool appendTypes(ModuleTypeList& module_types) const;
};

struct Point
{
  PriorityNumber priority = kDefaultPriority;
  TimestampNumber timestamp = 0;
  Modules modules;
  QString name;
  QUuid cid;  // Consumer: owner of point based on priority/expiration

  // not compared in equals
  Timepoint received = std::chrono::steady_clock::now();  // Consumer/Discovery: point received for expiraton
  bool expired = false;                                   // Consumer: track expired state

  bool equals(const Point& other) const { return priority == other.priority && timestamp == other.timestamp && modules == other.modules && name == other.name && cid == other.cid; }

  bool isTransformExpired() const;
  bool isAdvertExpired() const;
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

  bool isAdvertExpired() const;
};

typedef std::map<SystemNumber, System> SystemList;
typedef std::set<SystemNumber> SystemNumberList;

QString SystemListText(const SystemList& systems);

struct Endpoint
{
  QString name;
  AddrList addrs;
  ModuleTypeList module_types;
  Timepoint received = std::chrono::steady_clock::now();

  bool isAdvertExpired() const;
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

    QString toString() const;
  };

  struct SeqTime
  {
    FolioNumber folio = 0;
    PageNumber page = 0;
    QElapsedTimer timer;
  };

  struct Sequence
  {
    typedef std::unordered_map<SystemNumber, SeqTime> SystemSequenceList;

    SystemSequenceList transform;
    SeqTime advert_module;
    SeqTime advert_name;
    SeqTime advert_system;
  };

  typedef std::map<QUuid, Sequence> SequenceList;

  Type type = Type::kUnknown;
  QUuid cid;
  FolioNumber folio = 0;
  PageNumber page = 0;
  PageNumber last_page = 0;
  QString name;
  Advert advert;
  SystemList systems;

  void Clear() { *this = Message(); }
  bool FromDatagram(const QByteArray& datagram);
  bool ToDatagram(QByteArray& datagram) const;
  void Increment(SequenceList& seqs);
  bool Validate(SequenceList& seqs) const;
  QString toString() const;

  static bool HasOTPHeader(const QByteArray& datagram);
  static QByteArray ToProtocolString(const QString& str);
  static QString FromProtocolString(const QByteArray& str);
  static QString TypeName(Type type);
  static QString AdvertTypeName(AdvertType type);
  static QString OpName(Op op);

private:
  bool FromDatagramTransform(QDataStream& st, qint64 end_pos);
  bool FromDatagramAdvert(QDataStream& st, qint64 end_pos);
  bool ToDatagramTransform(QDataStream& st) const;
  bool ToDatagramTransformPoint(QDataStream& st, GroupNumber group_number, PointNumber point_number, const Point& point) const;
  bool ToDatagramTransformModule(QDataStream& st, const Modules& modules, ModuleType module_type) const;
  bool ToDatagramAdvert(QDataStream& st) const;
  bool ToDatagramAdvertModule(QDataStream& st) const;
  bool ToDatagramAdvertName(QDataStream& st) const;
  bool ToDatagramAdvertSystem(QDataStream& st) const;

  static bool WriteLength(QDataStream& st, int64_t pos);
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
    Node(const QString& name, Network& network);
    virtual ~Node();
    const QString& GetNodeName() const { return name_; }
    virtual void Tick() = 0;
    virtual void Recv(const QHostAddress& addr, const Message& message) = 0;

    void JoinAdvertMulticastGroup(bool b) { network_.JoinMulticastGroup(this, MulticastAdvertIP(), b); }
    void JoinSystemMulticastGroup(SystemNumber system, bool b) { network_.JoinMulticastGroup(this, MulticastTransformIP(system), b); }

  protected:
    QString name_;
    Network& network_;
  };

  struct Options
  {
    bool log_recv = false;
    bool log_send = false;
    bool drop_out_of_sequence = true;
  };

  typedef std::vector<QNetworkInterface> InterfaceList;

  Network() = default;
  ~Network();

  Callbacks* GetCallbacks() const { return callbacks_; }
  void SetCallbacks(Callbacks* callbacks) { callbacks_ = callbacks; }
  void Tick(qint64 timeout = 10);
  void Recv(const QHostAddress& addr, const QByteArray& datagram);
  void RegisterNode(Node* node, bool b);
  void JoinMulticastGroup(Node* node, const QString& addr, bool b);
  void Send(Message& message, const QHostAddress& addr);
  const InterfaceList& GetInterfaces() const { return ifaces_; }
  void SetInterfaces(const InterfaceList& ifaces);
  const Options& GetOptions() const { return options_; }
  void SetOptions(const Options& options) { options_ = options; }
  void NetworkChanged();
  void Log(const QString& text, QtMsgType type = QtInfoMsg);
  void LogState();

  static QString MulticastTransformIP(SystemNumber system) { return QLatin1String("239.159.1.") + QString::number(system); }
  static QString MulticastAdvertIP() { return QLatin1String("239.159.2.1"); }
  static QString InterfaceDescription(const QNetworkInterface& iface);
  static QString InterfaceListDescription(const InterfaceList& ifaces);
  static QString GetInterfaceAddr(const QNetworkInterface& iface);

private:
  typedef std::map<QString, InterfaceList> MulticastJoinsList;
  typedef std::unordered_map<Node*, AddrList> NodeList;
  typedef std::shared_ptr<QUdpSocket> UdpSocket;

  struct BoundSocket
  {
    QString addr;
    UdpSocket sock;
  };

  struct Retry
  {
  public:
    void reset() { timer.invalidate(); }
    bool retry();
    int getAttempt() const { return attempt; }

  private:
    QElapsedTimer timer;
    int attempt = 0;
  };

  typedef std::vector<BoundSocket> SocketList;

  Callbacks* callbacks_ = nullptr;
  UdpSocket recv_sock_;  // single recv socket for all incoming datagrams on kPort (including both multicast and unicast discovery replies)
  Retry recv_retry_;
  SocketList send_socks_;  // send multicast replies on all interfaces
  NodeList nodes_;
  MulticastJoinsList joins_;
  QByteArray send_datagram_;
  QByteArray recv_datagram_;
  std::optional<QAbstractSocket::SocketError> write_error_;
  InterfaceList ifaces_;
  Options options_;
  Message::SequenceList send_seqs_;
  Message::SequenceList recv_seqs_;

  void UpdateMulticastJoins();
  bool DidJoin(const QString& addr, const QNetworkInterface& iface) const;
  void AddSendSockets(const InterfaceList& ifaces);
};

class Discovery : public Network::Node
{
public:
  class Callbacks
  {
  public:
    virtual void DiscoveryCallback_ProducerChanged(Change change, const QUuid& cid, const Discovered& producer) = 0;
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
  void SetName(const QString& name) { props_.name = name; }
  const QUuid& GetCID() const { return props_.cid; }
  void SetCID(const QUuid& cid) { props_.cid = cid; }
  void Tick() override;
  void Recv(const QHostAddress& addr, const Message& message) override;
  void Log(const QString& text, QtMsgType type = QtInfoMsg);
  void LogState();

private:
  Mode mode_ = Mode::kSystemNumbers;
  Callbacks* callbacks_ = nullptr;
  Message props_;
  QElapsedTimer advert_timer_;
  DiscoveredList producers_;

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
    virtual void ConsumerCallback_ProducerChanged(Change change, const QUuid& cid, const Endpoint& producer) = 0;
    virtual void ConsumerCallback_PointChanged(Change change, const Frame& frame, const Point& point) = 0;
    virtual void ConsumerCallback_Log(const LogMsg& msg) = 0;
  };

  explicit Consumer(Network& network, const QString& name = QString(), const ModuleTypeList& module_types = {}, const QUuid& cid = QUuid::createUuid());

  Callbacks* GetCallbacks() const { return callbacks_; }
  void SetCallbacks(Callbacks* callbacks) { callbacks_ = callbacks; }
  const EndpointList& GetProducers() const { return producers_; }
  const QString& GetName() const { return props_.name; }
  void SetName(const QString& name) { props_.name = name; }
  const ModuleTypeList& GetModuleTypes() const { return props_.advert.module_types; }
  void SetModuleTypes(const ModuleTypeList& module_types) { props_.advert.module_types = module_types; }
  const QUuid& GetCID() const { return props_.cid; }
  void SetCID(const QUuid& cid) { props_.cid = cid; }
  const SystemList& GetSystems() const { return systems_; }
  void SetSystems(const SystemNumberList& systems);
  void Tick() override;
  void Recv(const QHostAddress& addr, const Message& message) override;
  void Log(const QString& text, QtMsgType type = QtInfoMsg);
  void LogState();

private:
  Callbacks* callbacks_ = nullptr;
  Message props_;
  QElapsedTimer advert_timer_;
  SystemList systems_;
  EndpointList producers_;

  void TickAdvert();
  void TickProducers();
  void TickPoints();
  void AddProducer(const Message& message, const QHostAddress& addr);
  void MergeTransform(const Message& message);
};

class Producer : public Network::Node
{
public:
  class Callbacks
  {
  public:
    virtual void ProducerCallback_ConsumerChanged(Change change, const QUuid& cid, const Endpoint& consumer) = 0;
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
  Change SetPoint(const Frame& frame, const Point& point);
  bool RemovePoint(const Frame& frame);
  bool RemoveAllPoints();
  void Tick() override;
  void Recv(const QHostAddress& addr, const Message& message) override;
  void Log(const QString& text, QtMsgType type = QtInfoMsg);
  void LogState();

private:
  Callbacks* callbacks_ = nullptr;
  EndpointList consumers_;
  ModuleTypeList mods_;  // global module types all consumers are interested in
  Message props_;
  QElapsedTimer resend_;

  void TickConsumers();
  void TickResend();
  void HandleAdvert(const Message& request, const QHostAddress& addr);
  void UpdateModulesTypes();
  void SendPoint(const Frame& frame, const Point& send_point);
  void SendPoints(const SystemList& send_points, bool full_point_set);
};
}  // namespace otp
