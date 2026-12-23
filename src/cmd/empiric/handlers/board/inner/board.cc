#include "cmd/empiric/handlers/board/inner/board.h"

namespace empiric::cmd::empiric::handlers::board {

std::string Board::Listen() const {
    std::string address = host.empty() ? "localhost" : host;
    if (address.find(':') != std::string::npos) {
        address = "[" + address + "]";
    }
    return "http://" + address + ":" + std::to_string(port);
}

} // namespace empiric::cmd::empiric::handlers::board
