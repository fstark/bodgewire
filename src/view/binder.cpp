#include "view/binder.hpp"

#include <algorithm>

#include "sim/check.hpp"

namespace bw {

std::vector<float> TabTops(std::size_t count, float top, float bottom, float tabHeight,
                           float step) {
    if (count > 1) {
        const float room = bottom - top - tabHeight;  // for the tops after the first
        step = std::clamp(room / static_cast<float>(count - 1), 0.0f, step);
    }
    std::vector<float> tops(count);
    for (std::size_t i = 0; i < count; ++i) {
        tops[i] = top + step * static_cast<float>(i);
    }
    return tops;
}

float TabsBottom(std::size_t count, float top, float tabHeight) {
    if (count == 0) {
        return top;
    }
    return top + kMinTabStep * static_cast<float>(count - 1) + tabHeight;
}

void Binder::frame(bool out, std::optional<std::size_t> selected, bool hasContents) {
    const BinderPlace before = here();
    if (selected && selected != selected_ && hasContents) {
        contents_ = selected;
    }
    const bool comingOut = out && !out_;
    if (comingOut) {
        divider_ = shown_.value_or(Divider::User);
        shown_.reset();
        if (divider_ == Divider::Sheet) {  // --manual sheet: the first pinned one (P8o)
            if (sheets_.empty()) {
                divider_ = Divider::User;
            } else {
                sheet_ = sheets_.front();
            }
        }
    } else if (out && selected && selected != selected_ && divider_ != Divider::Sheet) {
        divider_ = Divider::Datasheets;
    }
    selected_ = selected;
    out_ = out;
    if (out && !comingOut && here() != before) {
        record(before);
    }
}

void Binder::turn(Divider divider) {
    Check(divider != Divider::Sheet, "a pinned sheet is opened by openSheet");
    if (divider != divider_) {
        record(here());
        divider_ = divider;
    }
}

BinderPlace Binder::here() const {
    switch (divider_) {
    case Divider::Datasheets:
        return {divider_, selected_};
    case Divider::Contents:
        return {divider_, contents_};
    case Divider::Sheet:
        return {divider_, sheet_};
    default:
        return {divider_, std::nullopt};
    }
}

void Binder::scrolled(const BinderPlace& page, float y) { scrolls_[{page.divider, page.chip}] = y; }

std::optional<Binder::Visit> Binder::back() {
    if (history_.empty()) {
        return std::nullopt;
    }
    return go(history_, ahead_);
}

std::optional<Binder::Visit> Binder::forward() {
    if (ahead_.empty()) {
        return std::nullopt;
    }
    return go(ahead_, history_);
}

Binder::Visit Binder::go(std::vector<BinderPlace>& from, std::vector<BinderPlace>& to) {
    to.push_back(here());
    BinderPlace place = from.back();
    from.pop_back();
    if (place.divider == Divider::Sheet && !std::ranges::contains(sheets_, place.chip.value())) {
        place.divider = Divider::Datasheets;  // its tab gone: the chip on Datasheets (P8o)
    }
    divider_ = place.divider;
    if (place.divider == Divider::Sheet) {
        sheet_ = *place.chip;
    } else if (place.divider == Divider::Datasheets) {
        selected_ = place.chip;
    } else if (place.divider == Divider::Contents) {
        contents_ = place.chip;
    }
    const auto scroll = scrolls_.find({place.divider, place.chip});
    return Visit{place, scroll != scrolls_.end() ? scroll->second : 0.0f};
}

void Binder::showList() {
    const BinderPlace before = here();
    divider_ = Divider::Datasheets;
    selected_.reset();  // the caller deselects the Board: the next frame() sees no change
    if (here() != before) {
        record(before);
    }
}

void Binder::record(const BinderPlace& from) {
    ahead_.clear();
    if (!history_.empty() && history_.back() == from) {
        return;
    }
    history_.push_back(from);
    if (history_.size() > kHistory) {
        history_.erase(history_.begin());
    }
}

void Binder::openContents(std::size_t component) {
    const BinderPlace before = here();
    contents_ = component;
    if (out_) {
        divider_ = Divider::Contents;
        if (here() != before) {
            record(before);
        }
    } else {
        shown_ = Divider::Contents;
    }
}

bool Binder::pin(std::size_t chip) {
    const auto found = std::ranges::find(sheets_, chip);
    if (found == sheets_.end()) {
        if (full()) {
            return false;
        }
        sheets_.push_back(chip);
    }
    if (out_) {
        openSheet(static_cast<std::size_t>(std::ranges::find(sheets_, chip) - sheets_.begin()));
    }
    return true;
}

void Binder::openSheet(std::size_t index) {
    const BinderPlace before = here();
    divider_ = Divider::Sheet;
    sheet_ = sheets_.at(index);
    if (here() != before) {
        record(before);
    }
}

void Binder::unpin(std::size_t index) {
    const std::size_t chip = sheets_.at(index);
    sheets_.erase(sheets_.begin() + static_cast<std::ptrdiff_t>(index));
    if (divider_ == Divider::Sheet && sheet_ == chip) {
        const BinderPlace before = here();
        divider_ = Divider::Datasheets;
        record(before);
    }
}

void Binder::moveSheet(std::size_t from, std::size_t to) {
    const std::size_t chip = sheets_.at(from);
    sheets_.erase(sheets_.begin() + static_cast<std::ptrdiff_t>(from));
    to = std::min(to, sheets_.size());
    sheets_.insert(sheets_.begin() + static_cast<std::ptrdiff_t>(to), chip);
}

std::optional<std::size_t> Binder::sheet() const {
    if (divider_ == Divider::Sheet) {
        return sheet_;
    }
    return std::nullopt;
}

}  // namespace bw
