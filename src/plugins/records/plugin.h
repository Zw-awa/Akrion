#pragma once
#include "recorder.h"
class RecordsPlugin final : public QObject, public akrion::sdk::Plugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID AKRION_PLUGIN_IID FILE "metadata.json")
    Q_INTERFACES(akrion::sdk::Plugin)
  public:
    bool start(akrion::sdk::Host &, QString *) override;
    void stop() override { recorder.reset(); }

  private:
    std::unique_ptr<Recorder> recorder;
};
