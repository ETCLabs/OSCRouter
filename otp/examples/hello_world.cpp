#include "my_otp.h"

#include <memory>
#include <QtCore/QCoreApplication>

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  std::unique_ptr<MyOTP> my_otp = std::make_unique<MyOTP>();
  int result = app.exec();
  my_otp.reset();
  return result;
}
