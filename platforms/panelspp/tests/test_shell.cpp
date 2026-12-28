/* Tests of the desktop shell's rules (shell/model.hpp), run on the PC. */
#include "check.hpp"
#include "../shell/model.hpp"

namespace
{

using namespace ppshell;

struct Window {
    int minimised;
};

static const ScreenSize kScreen = {720, 348, 12};

static void test_z_order()
{
    static ZOrder<Window, 3> order;
    Window a = {0}, b = {0}, c = {0}, d = {0};

    CHECK(order.top() == 0);
    order.raise(&a);
    order.raise(&b);
    order.raise(&c);
    CHECK(order.count() == 3 && order.top() == &c);
    order.raise(&a);
    CHECK(order.count() == 3 && order.top() == &a && order.at(0) == &b);
    order.raise(&d); /* full */
    CHECK(order.count() == 3 && order.top() == &a);
    a.minimised = 1;
    CHECK(order.top() == &c);
    order.remove(&c);
    CHECK(order.count() == 2 && order.top() == &b);
}

static void test_placement()
{
    static Placement placement;
    bool framed = false;
    Frame first = placement.place(kScreen, 144, 98, 0, framed);
    CHECK(framed);
    CHECK(first.x == 5 && first.y == 16 && first.width == 150 && first.height == 114);
    Frame beside = placement.place(kScreen, 144, 98, first.x + first.width, framed);
    CHECK(beside.x == 165 && beside.y == 16);
    /* No room to the right: the cascade, a step further each time. */
    Frame one = placement.place(kScreen, 600, 200, 400, framed);
    Frame two = placement.place(kScreen, 600, 200, 400, framed);
    CHECK(one.x == 13 && one.y == 28);
    CHECK(two.x == 53 && two.y == 42);
    /* A window of the whole screen has no border. */
    Frame full = placement.place(kScreen, 0, 0, 0, framed);
    CHECK(!framed && full.x == 0 && full.y == 12 && full.width == 720 && full.height == 336);
}

static void test_drag_and_size()
{
    int x = 100, y = 0, width = 0, height = 0;
    clamp_drag(kScreen, 150, x, y);
    CHECK(y == 12 && (x + kBorder) % 8 == 0);
    x = 5000;
    y = 5000;
    clamp_drag(kScreen, 150, x, y);
    CHECK(x <= kScreen.width - 24 && y == kScreen.height - kTitleHeight);

    const Frame frame = {5, 16, 150, 114};
    CHECK(edges_at(frame, 70, 70) == 0);
    CHECK(edges_at(frame, 4, 70) == 0);
    CHECK(edges_at(frame, 5, 70) == kEdgeLeft);
    CHECK(edges_at(frame, 154, 70) == kEdgeRight);
    CHECK(edges_at(frame, 70, 129) == kEdgeBottom);
    CHECK(edges_at(frame, 154, 120) == (kEdgeRight | kEdgeBottom));
    CHECK(edges_at(frame, 8, 129) == (kEdgeLeft | kEdgeBottom));
    CHECK(shape_of(0) == kArrow && shape_of(kEdgeLeft) == kSizeHorizontal && shape_of(kEdgeBottom) == kSizeVertical);
    CHECK(shape_of(kEdgeLeft | kEdgeBottom) == kSizeNesw && shape_of(kEdgeRight | kEdgeBottom) == kSizeNwse);

    sized(kScreen, frame, 144, 98, kEdgeRight | kEdgeBottom, 30, 10, x, width, height);
    CHECK(x == 5 && width == 176 && height == 108);
    sized(kScreen, frame, 144, 98, kEdgeLeft, 500, 0, x, width, height);
    CHECK(width == kMinWidth && height == 98 && x == 5 + 150 - kMinWidth - 2 * kBorder);
    sized(kScreen, frame, 144, 98, kEdgeRight | kEdgeBottom, 5000, 5000, x, width, height);
    CHECK(width <= kScreen.width - 2 * kBorder && width % 8 == 0);
    CHECK(height == kScreen.height - 16 - kTitleHeight - kBorder - 1);
}

static void test_menu_and_bar()
{
    static MenuModel menu;
    char clock[12];

    menu.open(3);
    CHECK(menu.count() == 4 && menu.selected() == 0);
    menu.select(-1);
    CHECK(menu.selected() == 3 && menu.is_exit(3) && !menu.is_exit(0));
    menu.select(menu.selected() + 1);
    CHECK(menu.selected() == 0);
    CHECK(menu.entry_at(0) == -1 && menu.entry_at(1) == 0 && menu.entry_at(13) == 1 && menu.entry_at(200) == -1);

    CHECK(task_button_width(720, 0) == 0 && task_button_width(720, 2) == 96);
    CHECK(task_button_width(640, 7) == 74);

    format_clock(14UL * 3600UL + 5UL * 60UL, false, clock);
    CHECK_TEXT(clock, " 14:05");
    format_clock(14UL * 3600UL + 5UL * 60UL, true, clock);
    CHECK_TEXT(clock, " 2:05p");
    format_clock(0UL, true, clock);
    CHECK_TEXT(clock, "12:00a");
}

} // namespace

int main()
{
    test_z_order();
    test_placement();
    test_drag_and_size();
    test_menu_and_bar();
    return check_report();
}
