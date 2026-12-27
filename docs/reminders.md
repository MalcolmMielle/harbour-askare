---
layout: default
title: Reminders
parent: Using Askare
nav_order: 4
---

# Reminders

A task with a due date can carry a reminder: at the due time, 5, 15, 30, 60 or 120 minutes before it, or a day before. The choice sits in the editor, below the due date, and is written into the task itself, so the server and its other clients see the same alarm.

Clearing the due date clears the reminder, since there is nothing left for it to count back from.

## When a reminder arrives

The `askare-daemon` user service checks stored tasks every minute, whether the app is open or closed. It starts with the Sailfish OS user session and is restarted by systemd if it fails. A reminder whose moment passes while the phone is suspended arrives when the phone wakes; the timer does not wake a suspended phone itself.

The notice carries the title of the task, when it is due, and the title of its parent when the task is a subtask. Tapping it, or its **Open** action, opens the task. **Done** completes the task without opening the editor, and the daemon uploads the change when it can reach the server. Each reminder is announced once: changing the due date or the offset makes a new moment, which is announced in its turn.

A notice waits as long as it is left alone. Its actions are D-Bus calls to the app's existing `org.frapps.harbour-askare` name, so tapping one can start the GUI through the desktop file's `ExecDBus=harbour-askare` activation even after it was closed.

A reminder turns the display on and shows on the lock screen. The daemon asks the active profile before publishing and includes the calendar alarm tone only when the profile is not silent.
