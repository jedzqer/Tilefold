#pragma once
#include <windows.h>
#include <cstdlib>

namespace tf::core {
class DesktopClick {
    POINT origin_{};
    bool owned_ = false;
public:
    bool Begin(POINT pt, bool desktop) {
        origin_ = pt;
        return owned_ = desktop;
    }
    template<class HitTest, class Request>
    bool End(POINT pt, HitTest desktop, Request request) {
        if (!owned_) return false;
        owned_ = false;
        if (std::abs(pt.x - origin_.x) <= ::GetSystemMetrics(SM_CXDRAG) &&
            std::abs(pt.y - origin_.y) <= ::GetSystemMetrics(SM_CYDRAG)) {
            request(origin_);
        } else if (desktop(pt)) {
            request(pt);
        }
        return true;
    }
};
}
