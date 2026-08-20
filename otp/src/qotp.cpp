#include "otp/qotp.h"

namespace otp
{
QNetwork::QNetwork(QObject* parent /*= nullptr*/)
  : QObject(parent)
{
  network_.SetCallbacks(this);
  ticker_.setSingleShot(true);
  connect(&ticker_, &QTimer::timeout, this, &QNetwork::tick);
}

void QNetwork::tick()
{
  network_.Tick();
  ticker_.start(10);
}

void QNetwork::NetworkCallback_Log(const LogMsg& msg)
{
  emit log(msg.type, msg.text);
}

QDiscovery::QDiscovery(QNetwork& parent, Discovery::Mode mode, const QString& name, const QUuid& cid /*= QUuid::createUuid()*/)
  : QObject(&parent)
  , discovery_(parent.obj(), mode, name, cid)
{
  discovery_.SetCallbacks(this);
}

void QDiscovery::DiscoveryCallback_ProducerChanged(EndpointChange change, const QUuid& cid, const Discovered& producer)
{
  switch (change)
  {
    case EndpointChange::kAppeared: emit producerAppeared(cid, producer); break;
    case EndpointChange::kExpired: emit producerExpired(cid, producer); break;
    case EndpointChange::kUpdated: emit producerChanged(cid, producer); break;
    default: break;
  }
}

void QDiscovery::DiscoveryCallback_Log(const LogMsg& msg)
{
  emit log(msg.type, msg.text);
}

QConsumer::QConsumer(QNetwork& parent, const QString& name, const ModuleTypeList& module_types, const SystemNumberList& systems, const QUuid& cid /*= QUuid::createUuid()*/)
  : QObject(&parent)
  , consumer_(parent.obj(), name, module_types, cid)
{
  consumer_.SetCallbacks(this);
  consumer_.SetSystems(systems);
}

void QConsumer::ConsumerCallback_ProducerChanged(EndpointChange change, const QUuid& cid, const Endpoint& producer)
{
  switch (change)
  {
    case EndpointChange::kAppeared: emit producerAppeared(cid, producer); break;
    case EndpointChange::kExpired: emit producerExpired(cid, producer); break;
    case EndpointChange::kUpdated: emit producerChanged(cid, producer); break;
    default: break;
  }
}

void QConsumer::ConsumerCallback_PointChanged(PointChange change, const Frame& frame, const Point& point)
{
  switch (change)
  {
    case PointChange::kNone: emit pointUnchanged(frame, point); break;
    case PointChange::kSystemAppeared: emit systemAppeared(frame, point); break;
    case PointChange::kGroupAppeared: emit groupAppeared(frame, point); break;
    case PointChange::kPointAppeared: emit pointAppeared(frame, point); break;
    case PointChange::kPointUpdated: emit pointChanged(frame, point); break;
    default: break;
  }
}

void QConsumer::ConsumerCallback_Log(const LogMsg& msg)
{
  emit log(msg.type, msg.text);
}

QProducer::QProducer(QNetwork& network, const QString& name, const QUuid& cid /*= QUuid::createUuid()*/)
  : QObject(&network)
  , producer_(network.obj(), name, cid)
{
  producer_.SetCallbacks(this);
}

void QProducer::ProducerCallback_ConsumerChanged(EndpointChange change, const QUuid& cid, const Endpoint& producer)
{
  switch (change)
  {
    case EndpointChange::kAppeared: emit consumerAppeared(cid, producer); break;
    case EndpointChange::kExpired: emit consumerExpired(cid, producer); break;
    case EndpointChange::kUpdated: emit consumerChanged(cid, producer); break;
    default: break;
  }
}

void QProducer::ProducerCallback_Log(const LogMsg& msg)
{
  emit log(msg.type, msg.text);
}
}  // namespace otp
