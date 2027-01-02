// Exercise the real joystick lock timer methods with a fake Zephyr timer.
#include "test.h"
#include "NodePrefs.h"

namespace {

struct k_timer {
    bool active = false;
    uint32_t timeout = 0;
};
constexpr uint32_t K_NO_WAIT = 0;
constexpr uint32_t K_MSEC(uint32_t ms) { return ms; }
void k_timer_stop(k_timer *t) { t->active = false; }
void k_timer_start(k_timer *t, uint32_t ms, uint32_t) {
    t->active = true;
    t->timeout = ms;
}

int saves = 0;
void mesh_save_prefs() { ++saves; }

struct JoystickUITask {
    NodePrefs *_prefs;
    k_timer _lock_timer;
    static constexpr uint32_t LOCK_AFTER_MS = 60000UL;
    void scheduleLockTimer();
    bool isAutoLockEnabled() const;
    void toggleAutoLock();
};

#include "joystick_lock.inc"

}  // namespace

TEST(joystick_auto_lock, "UNIT-JOY-007", "Disabling auto-lock cancels the timer, preserves display timeout, and re-enabling restarts it") {
    NodePrefs prefs;
    initNodePrefs(&prefs);
    prefs.screen_off_secs = 30;
    JoystickUITask task{&prefs, {}};
    saves = 0;
    CHECK(task.isAutoLockEnabled());
    task.scheduleLockTimer();
    CHECK(task._lock_timer.active && task._lock_timer.timeout == 60000);
    task.toggleAutoLock();
    CHECK(!task.isAutoLockEnabled() && !task._lock_timer.active && saves == 1);
    task.scheduleLockTimer();
    CHECK(!task._lock_timer.active);
    task.toggleAutoLock();
    CHECK(task.isAutoLockEnabled() && task._lock_timer.active && saves == 2);
    CHECK(task._lock_timer.timeout == 60000 && prefs.screen_off_secs == 30);
}
