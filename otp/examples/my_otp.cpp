#include "my_otp.h"

MyOTP::MyOTP(QObject* parent /*= nullptr*/)
  : QObject(parent)
{
  otp::Version ver = otp::GetVersion();
  qInfo() << QStringLiteral("otp v%1.%2.%3.%4").arg(ver.major).arg(ver.minor).arg(ver.patch).arg(ver.build);

  otp::Network::Options options;
  options.log_recv = true;
  options.log_send = true;

  network_ = std::make_unique<otp::QNetwork>();
  network_->obj().SetOptions(options);
  connect(network_.get(), &otp::QNetwork::log, this, &MyOTP::onLog);

  otp::ModuleTypeList mods = {otp::ModuleType::kPos, otp::ModuleType::kETCEdgify, otp::ModuleType::kETCFixtureInfo};
  otp::SystemNumberList systems = {1, 4};
  consumer_ = std::make_unique<otp::QConsumer>(*network_.get(), "Example-Consumer", mods, systems);
  connect(consumer_.get(), &otp::QConsumer::producerAppeared, this, &MyOTP::consumerOnProducerAppeared);
  connect(consumer_.get(), &otp::QConsumer::pointChanged, this, &MyOTP::consumerOnPointChanged);
  connect(consumer_.get(), &otp::QConsumer::log, this, &MyOTP::onLog);

  producer_ = std::make_unique<otp::QProducer>(*network_.get(), "Example-Producer");
  connect(producer_.get(), &otp::QProducer::consumerAppeared, this, &MyOTP::producerOnConsumerAppeared);
  connect(producer_.get(), &otp::QProducer::log, this, &MyOTP::onLog);

  discovery_ = std::make_unique<otp::QDiscovery>(*network_.get(), otp::Discovery::Mode::kAll, "Example-Discovery");
  connect(discovery_.get(), &otp::QDiscovery::producerAppeared, this, &MyOTP::discoveryOnProducerAppeared);
  connect(discovery_.get(), &otp::QDiscovery::producerChanged, this, &MyOTP::discoveryOnProducerChanged);
  connect(discovery_.get(), &otp::QDiscovery::producerExpired, this, &MyOTP::discoveryOnProducerExpired);
  connect(discovery_.get(), &otp::QDiscovery::log, this, &MyOTP::onLog);

  QTimer* timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, &MyOTP::movePoints);
  timer->start(1000);

  network_->start();
}

void MyOTP::movePoints()
{
  t_ += 0.01f;
  float s = sinf(t_);
  float c = cosf(t_);

  otp::Point point;
  point.name = "A";
  point.modules.pos = otp::Vector3(qRound(s * 100), qRound(s * 1000), qRound(s * 10000));
  producer_->obj().SetPoint(otp::Frame(1, 2, 3), point);

  point.name = "B";
  point.modules.pos = otp::Vector3(qRound(c * 100), qRound(c * 1000), qRound(c * 10000));
  producer_->obj().SetPoint(otp::Frame(4, 5, 6), point);
}

void MyOTP::consumerOnProducerAppeared(const QUuid& cid, const otp::Endpoint& producer)
{
  qInfo() << "consumer: producer appeared" << cid << producer.toString();
}

void MyOTP::consumerOnPointChanged(const otp::Frame& frame, const otp::Point& point)
{
  qInfo() << "consumer: point changed" << frame.toString() << point.toString();
}

void MyOTP::producerOnConsumerAppeared(const QUuid& cid, const otp::Endpoint& consumer)
{
  qInfo() << "producer: consumer appeared" << cid << consumer.toString();
}

void MyOTP::discoveryOnProducerAppeared(const QUuid& cid, const otp::Discovered& producer)
{
  qInfo() << "discovery: producer appeared" << cid << producer.endpoint.toString();
}

void MyOTP::discoveryOnProducerExpired(const QUuid& cid, const otp::Discovered& producer)
{
  qInfo() << "discovery: producer expired" << cid << producer.endpoint.toString();
}

void MyOTP::discoveryOnProducerChanged(const QUuid& cid, const otp::Discovered& producer)
{
  qInfo() << "discovery: producer changed" << cid << producer.endpoint.toString();
}

void MyOTP::onLog(QtMsgType type, QString text)
{
  QDebug(type) << text;
}
