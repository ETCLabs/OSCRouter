#pragma once
#include "otp/qotp.h"

class MyOTP : public QObject
{
  Q_OBJECT

public:
  MyOTP(QObject* parent = nullptr);

private slots:
  void movePoints();

  // handle consumer signals
  void consumerOnProducerAppeared(const QUuid& cid, const otp::Endpoint& producer);
  void consumerOnPointChanged(const otp::Frame& frame, const otp::Point& point);

  // handle producer signals
  void producerOnConsumerAppeared(const QUuid& cid, const otp::Endpoint& consumer);

  // handle discovery signals
  void discoveryOnProducerAppeared(const QUuid& cid, const otp::Discovered& producer);
  void discoveryOnProducerExpired(const QUuid& cid, const otp::Discovered& producer);
  void discoveryOnProducerChanged(const QUuid& cid, const otp::Discovered& producer);

  void onLog(QtMsgType type, QString text);

private:
  std::unique_ptr<otp::QNetwork> network_;
  std::unique_ptr<otp::QConsumer> consumer_;
  std::unique_ptr<otp::QProducer> producer_;
  std::unique_ptr<otp::QDiscovery> discovery_;
  float t_ = 0;
};
