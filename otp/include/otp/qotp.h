#pragma once
#include "otp/otp.h"

namespace otp
{
class QNetwork : public QObject, private Network::Callbacks
{
  Q_OBJECT

public:
  explicit QNetwork(QObject* parent = nullptr);

  void start() { ticker_.start(); }
  Network& obj() { return network_; }

signals:
  void log(QtMsgType type, QString text);

private slots:
  void tick();

private:
  Network network_;
  QTimer ticker_;

  void NetworkCallback_Log(const LogMsg& msg) override;
};

class QDiscovery : public QObject, private Discovery::Callbacks
{
  Q_OBJECT

public:
  QDiscovery(QNetwork& parent, Discovery::Mode mode, const QString& name, const QUuid& cid = QUuid::createUuid());

  Discovery& obj() { return discovery_; }

signals:
  void producerAppeared(const QUuid& cid, const Discovered& producer);
  void producerExpired(const QUuid& cid, const Discovered& producer);
  void producerChanged(const QUuid& cid, const Discovered& producer);
  void log(QtMsgType type, QString text);

private:
  Discovery discovery_;

  void DiscoveryCallback_ProducerChanged(EndpointChange change, const QUuid& cid, const Discovered& producer) override;
  void DiscoveryCallback_Log(const LogMsg& msg) override;
};

class QConsumer : public QObject, private Consumer::Callbacks
{
  Q_OBJECT

public:
  QConsumer(QNetwork& parent, const QString& name, const ModuleTypeList& module_types, const SystemNumberList& systems, const QUuid& cid = QUuid::createUuid());

  Consumer& obj() { return consumer_; }

signals:
  void producerAppeared(const QUuid& cid, const Endpoint& producer);
  void producerExpired(const QUuid& cid, const Endpoint& producer);
  void producerChanged(const QUuid& cid, const Endpoint& producer);
  void systemAppeared(const Frame& frame, const Point& point);
  void groupAppeared(const Frame& frame, const Point& point);
  void pointAppeared(const Frame& frame, const Point& point);
  void pointChanged(const Frame& frame, const Point& point);
  void pointUnchanged(const Frame& frame, const Point& point);
  void log(QtMsgType type, QString text);

private:
  Consumer consumer_;

  void ConsumerCallback_ProducerChanged(EndpointChange change, const QUuid& cid, const Endpoint& producer) override;
  void ConsumerCallback_PointChanged(PointChange change, const Frame& frame, const Point& point) override;
  void ConsumerCallback_Log(const LogMsg& msg) override;
};

class QProducer : public QObject, private Producer::Callbacks
{
  Q_OBJECT

public:
  QProducer(QNetwork& network, const QString& name, const QUuid& cid = QUuid::createUuid());

  Producer& obj() { return producer_; }

signals:
  void consumerAppeared(const QUuid& cid, const Endpoint& consumer);
  void consumerExpired(const QUuid& cid, const Endpoint& consumer);
  void consumerChanged(const QUuid& cid, const Endpoint& consumer);
  void log(QtMsgType type, QString text);

private:
  Producer producer_;

  void ProducerCallback_ConsumerChanged(EndpointChange change, const QUuid& cid, const Endpoint& consumer) override;
  void ProducerCallback_Log(const LogMsg& msg) override;
};
}  // namespace otp
