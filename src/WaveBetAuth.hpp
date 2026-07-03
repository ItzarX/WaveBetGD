#pragma once

#include <functional>
#include <string>

namespace wavebet::auth {

void startLogin(std::function<void(bool success, std::string message)> onDone);

bool isLoginInProgress();

}
