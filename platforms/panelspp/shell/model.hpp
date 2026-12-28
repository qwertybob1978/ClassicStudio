// The desktop shell's rules without a screen: stacking order, where windows open, dragging and sizing limits, the
// Start menu's selection, the task bar's layout and the clock. The PC tests run these; shell.hpp draws them.
#ifndef PP_SHELL_MODEL_HPP
#define PP_SHELL_MODEL_HPP

#include <stdio.h>

namespace ppshell {

// The same values as dwm_internal.h (window_manager.cpp checks that).
enum {
    kTitleHeight = 12,
    kItemHeight = 12,
    kBorder = 3,
    kGrip = 12,
    kMinWidth = 96,
    kMinHeight = 24,
    kEdgeLeft = 1,
    kEdgeRight = 2,
    kEdgeBottom = 4
};

enum Shape { kArrow, kSizeHorizontal, kSizeVertical, kSizeNwse, kSizeNesw };

struct ScreenSize {
    int width, height, menu_height;
};

struct Frame {
    int x, y, width, height;
};

// Windows from back to front. T has a member "minimised". No constructor: a static one starts empty.
template <class T, int N> class ZOrder {
public:
    void clear() { count_ = 0; }
    int count() const { return count_; }
    T *at(int index) const { return items_[index]; }

    void remove(const T *item)
    {
        int i, kept = 0;
        for (i = 0; i < count_; ++i)
            if (items_[i] != item) items_[kept++] = items_[i];
        count_ = kept;
    }

    // Puts the item in front, adding it when it is new.
    void raise(T *item)
    {
        remove(item);
        if (count_ < N) items_[count_++] = item;
    }

    // The frontmost item that is on screen, or null.
    T *top() const
    {
        int i;
        for (i = count_ - 1; i >= 0; --i)
            if (!items_[i]->minimised) return items_[i];
        return 0;
    }

private:
    T *items_[N];
    int count_;
};

// Where a new window goes: beside the open ones while there is room, then in a cascade.
class Placement {
public:
    void clear() { cascade_ = 0; }

    // width and height are the wanted client size; right is the right edge of the open windows (0: none). The result
    // is the outer frame; framed is false for a window that fills the screen and has no title bar.
    Frame place(const ScreenSize &screen, int width, int height, int right, bool &framed)
    {
        Frame frame;
        const int work = screen.height - screen.menu_height;
        if (width <= 0 || width > screen.width) width = screen.width;
        if (height <= 0 || height > work) height = work;
        framed = width + 2 * kBorder <= screen.width && height + 1 + kBorder + kTitleHeight <= work;
        if (!framed) {
            frame.x = ((screen.width - width) / 2) & ~7;
            frame.y = screen.menu_height;
            frame.width = width;
            frame.height = height;
            return frame;
        }
        frame.width = width + 2 * kBorder;
        frame.height = height + 1 + kBorder + kTitleHeight;
        frame.x = (right ? ((right + 8) / 8) * 8 : 0) + 8 - kBorder;
        frame.y = screen.menu_height + 4;
        if (frame.x + frame.width > screen.width) {
            frame.x = 16 - kBorder + (cascade_ % 6) * 40;
            frame.y = screen.menu_height + 16 + (cascade_ % 6) * 14;
            ++cascade_;
        }
        if (frame.x + frame.width > screen.width) frame.x = ((screen.width - frame.width + kBorder) / 8) * 8 - kBorder;
        if (frame.x < -kBorder) frame.x = -kBorder;
        if (frame.y + frame.height > screen.height) frame.y = screen.height - frame.height;
        return frame;
    }

private:
    int cascade_;
};

// Keeps a dragged window reachable and its client area on a byte boundary.
inline void clamp_drag(const ScreenSize &screen, int width, int &x, int &y)
{
    if (y < screen.menu_height) y = screen.menu_height;
    if (y > screen.height - kTitleHeight) y = screen.height - kTitleHeight;
    if (x > screen.width - 24) x = screen.width - 24;
    if (x < 24 - width) x = 24 - width;
    x = ((x + kBorder) / 8) * 8 - kBorder;
}

// Which edges of a frame the point is on: its border, and a longer piece of it at the two lower corners.
inline int edges_at(const Frame &frame, int x, int y)
{
    const int x2 = frame.x + frame.width - 1, y2 = frame.y + frame.height - 1;
    int edges = 0;
    if (x < frame.x || x > x2 || y < frame.y || y > y2) return 0;
    if (x < frame.x + kBorder) edges |= kEdgeLeft;
    if (x > x2 - kBorder) edges |= kEdgeRight;
    if (y > y2 - kBorder) edges |= kEdgeBottom;
    if ((edges & (kEdgeLeft | kEdgeRight)) && y > y2 - kGrip) edges |= kEdgeBottom;
    if ((edges & kEdgeBottom) && x < frame.x + kGrip) edges |= kEdgeLeft;
    if ((edges & kEdgeBottom) && x > x2 - kGrip) edges |= kEdgeRight;
    return edges;
}

inline Shape shape_of(int edges)
{
    if (edges & kEdgeBottom)
        return edges & kEdgeLeft ? kSizeNesw : edges & kEdgeRight ? kSizeNwse : kSizeVertical;
    return edges ? kSizeHorizontal : kArrow;
}

// The frame's left edge and the client size (a multiple of 8 wide) that a border dragged by dx, dy asks for.
inline void sized(const ScreenSize &screen, const Frame &frame, int client_width, int client_height, int edges, int dx,
                  int dy, int &x, int &width, int &height)
{
    int w = client_width, h = client_height, most;
    if (edges & kEdgeRight) w += dx;
    if (edges & kEdgeLeft) w -= dx;
    if (edges & kEdgeBottom) h += dy;
    most = screen.width - 2 * kBorder - 2;
    if (w > most) w = most;
    w = ((w + 4) / 8) * 8;
    if (w < kMinWidth) w = kMinWidth;
    most = screen.height - frame.y - kTitleHeight - kBorder - 1;
    if (h > most) h = most;
    if (h < kMinHeight) h = kMinHeight;
    x = edges & kEdgeLeft ? frame.x + frame.width - w - 2 * kBorder : frame.x;
    width = w;
    height = h;
}

// The Start menu's entries: the programs and, last, the way out. No constructor.
class MenuModel {
public:
    void open(int programs)
    {
        count_ = programs + 1;
        selected_ = 0;
    }
    int count() const { return count_; }
    int selected() const { return selected_; }
    void select(int index)
    {
        if (count_ > 0) selected_ = (index + count_) % count_;
    }
    bool is_exit(int index) const { return index == count_ - 1; }
    // The entry at a distance below the menu's top edge, or -1.
    int entry_at(int offset) const
    {
        const int index = offset > 0 ? (offset - 1) / kItemHeight : -1;
        return index < count_ ? index : -1;
    }

private:
    int count_, selected_;
};

// The width of one of the task buttons between Start and the clock.
inline int task_button_width(int screen_width, int count)
{
    int width = count ? (screen_width - 52 - 64) / count : 0;
    return width > 96 ? 96 : width;
}

// " 14:05", or " 2:05p" with a twelve hour clock. seconds counts from midnight; text holds 12 characters.
inline void format_clock(unsigned long seconds, bool twelve, char *text)
{
    const unsigned minutes = static_cast<unsigned>((seconds / 60UL) % 60UL);
    const unsigned hours = static_cast<unsigned>((seconds / 3600UL) % 24UL);
    if (twelve)
        sprintf(text, "%2u:%02u%c", hours % 12 ? hours % 12 : 12, minutes, hours < 12 ? 'a' : 'p');
    else
        sprintf(text, " %02u:%02u", hours, minutes);
}

} // namespace ppshell

#endif
