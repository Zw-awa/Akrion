#pragma once
#include <akrion/plugin.hpp>
class Fixture final : public QObject, public akrion::sdk::Plugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID AKRION_PLUGIN_IID FILE "metadata.json")
    Q_INTERFACES(akrion::sdk::Plugin)
  public:
    bool start(akrion::sdk::Host &, QString *) override;
    void stop() override;

  private:
    akrion::sdk::Host *host = nullptr;
};
