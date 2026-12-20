# Jheri Dorsay -- Favor of Erollisi Marr (task 700127) delivery target.
#
# The task system credits the Deliver activity (3) before EVENT_ITEM fires.
# Consume the matching Book of Love once that delivery has been credited, so
# Jheri keeps the book instead of the trade catch-all returning it to the
# player. Anything else - including a book handed over before the task is on
# this delivery step - stays in the hand-in bucket and is returned.

sub EVENT_ITEM {
    if (quest::istaskactive(700127)
        && quest::gettaskactivitydonecount(700127, 3) >= 1
        && quest::handin({ 976220 => 1 })) {
        return;
    }
}
