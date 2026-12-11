#include "otp/qotp.h"

namespace otp
{
QNetwork::QNetwork(QObject* parent /*= nullptr*/)
  : QObject(parent)
{
  network_.SetCallbacks(this);
  ticker_.setSingleShot(true);
  connect(&ticker_, &QTimer::timeout, this, &QNetwork::onTick, Qt::DirectConnection);
}

void QNetwork::onTick()
{
  network_.Tick();
  emit tick();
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

void QDiscovery::DiscoveryCallback_ProducerChanged(Change change, const QUuid& cid, const Discovered& producer)
{
  switch (change)
  {
    case Change::kAppeared: emit producerAppeared(cid, producer); break;
    case Change::kExpired: emit producerExpired(cid, producer); break;
    case Change::kUpdated: emit producerChanged(cid, producer); break;
    case Change::kUnchanged: emit producerUnchanged(cid, producer); break;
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

void QConsumer::ConsumerCallback_ProducerChanged(Change change, const QUuid& cid, const Endpoint& producer)
{
  switch (change)
  {
    case Change::kAppeared: emit producerAppeared(cid, producer); break;
    case Change::kExpired: emit producerExpired(cid, producer); break;
    case Change::kUpdated: emit producerChanged(cid, producer); break;
    case Change::kUnchanged: emit producerUnchanged(cid, producer); break;
    default: break;
  }
}

void QConsumer::ConsumerCallback_PointChanged(Change change, const Frame& frame, const Point& point)
{
  switch (change)
  {
    case Change::kAppeared: emit pointAppeared(frame, point); break;
    case Change::kExpired: emit pointExpired(frame, point); break;
    case Change::kUpdated: emit pointChanged(frame, point); break;
    case Change::kUnchanged: emit pointUnchanged(frame, point); break;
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

void QProducer::ProducerCallback_ConsumerChanged(Change change, const QUuid& cid, const Endpoint& producer)
{
  switch (change)
  {
    case Change::kAppeared: emit consumerAppeared(cid, producer); break;
    case Change::kExpired: emit consumerExpired(cid, producer); break;
    case Change::kUpdated: emit consumerChanged(cid, producer); break;
    case Change::kUnchanged: emit consumerUnchanged(cid, producer); break;
    default: break;
  }
}

void QProducer::ProducerCallback_Log(const LogMsg& msg)
{
  emit log(msg.type, msg.text);
}
}  // namespace otp
