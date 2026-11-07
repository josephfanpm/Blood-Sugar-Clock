# Diabetes Clock: product spec

The behavior this fork commits to, written as user stories and acceptance criteria. For the overview and trade-offs, see the [README](../README.md). Each flow links to the commit that implements it.

## Goal

Show the latest CGM reading where it can be seen without a phone, and never let a dangerous low go unnoticed because the device failed quietly.

## Non-goals

- Replacing the CGM app, its alerts, or a meter. This is not a medical device.
- Storing or analysing glucose history beyond the short graph on the clock.
- Being a general smart clock. Weather is the only non-glucose face besides the time.

## Flow 1: Urgent low keeps sounding until someone responds

Implemented in [dc2951d](https://github.com/josephfanpm/diabetesclock/commit/dc2951d), [BGAlarmManager.cpp](../src/BGAlarmManager.cpp).

**As** a person asleep near the clock, **I want** an urgent low to keep sounding until I press a button, **so that** a single missed melody, a Wi-Fi hiccup or a quiet face can't hide a dangerous low.

```gherkin
Feature: Urgent-low alarm

  Background:
    Given the urgent-low alarm is enabled
    And the current time is inside its alert windows

  Scenario: Urgent low replays without a pause
    Given a fresh reading below the urgent-low threshold
    When the alarm melody finishes
    Then the melody plays again without waiting for the repeat interval

  Scenario: The Time only face does not hold back an urgent low
    Given the Time only face is selected
    When a fresh reading falls below the urgent-low threshold
    Then the urgent-low alarm sounds

  Scenario: The alarm survives a Wi-Fi drop
    Given the urgent-low alarm is sounding
    When the clock loses its Wi-Fi connection
    Then the alarm keeps sounding

  Scenario: The alarm survives stale data
    Given the urgent-low alarm is sounding
    When no new reading arrives before the old-data threshold
    Then the alarm keeps sounding

  Scenario: Any button snoozes
    Given the urgent-low alarm is sounding
    When I press any button on the clock
    Then the sound stops at once
    And the snooze starts from the press

  Scenario: The alarm ends on recovery
    Given the urgent-low alarm is sounding
    When a fresh reading is above the urgent-low threshold
    Then the urgent-low alarm stops

  Scenario: A new alarm doesn't inherit a snooze
    Given the low alarm is snoozed
    When a fresh reading falls below the urgent-low threshold
    Then the urgent-low alarm sounds
```

## Flow 2: The clock recovers when readings stop

Implemented in [861472a](https://github.com/josephfanpm/diabetesclock/commit/861472a), [BGSourceManager.cpp](../src/BGSourceManager.cpp).

**As** someone who glances at the clock, **I want** it to reconnect on its own when readings stop, **so that** I'm not trusting a number that stopped updating hours ago.

```gherkin
Feature: Self-recovery from stalled data

  Scenario: No new reading for 15 minutes
    Given the clock is connected to its data source
    When 15 minutes pass without a new reading
    Then the clock shows that it is restarting
    And it restarts and signs in to the data source again

  Scenario: Readings keep arriving
    Given a new reading arrives at least every 15 minutes
    Then the clock does not restart
```

## Flow 3: Wi-Fi is set up in the installer

Implemented in [30758c6](https://github.com/josephfanpm/diabetesclock/commit/30758c6), [improv_consume.cpp](../src/improv_consume.cpp).

**As** a new owner, **I want** to choose my Wi-Fi in the same page I install from, **so that** I don't have to join a separate network on my phone.

```gherkin
Feature: Wi-Fi setup from the install page

  Scenario: Pick a network after flashing
    Given the firmware has just been installed from Chrome or Edge
    When I select Next
    Then I see nearby networks, without hidden ones
    When I pick a network and enter its password
    Then the clock joins that network
    And I can open the clock's settings page from the installer

  Scenario: Fallback when the installer has no Wi-Fi step
    Given the installer does not offer the Wi-Fi step
    When I join the nsclock network on my phone and open http://192.168.4.1/
    Then I can pick my Wi-Fi there
```

## Flow 4: A first-time setup is never blank

Implemented in [b4ddd7e](https://github.com/josephfanpm/diabetesclock/commit/b4ddd7e) and [01e9ccc](https://github.com/josephfanpm/diabetesclock/commit/01e9ccc).

**As** a new owner, **I want** every face to work on first boot, **so that** I see what the clock can do before I configure anything.

```gherkin
Feature: First-run defaults

  Scenario: All faces start active
    Given a newly set up clock
    Then all five faces are active
    And Value and delta is the default face

  Scenario: Weather is never blank
    Given no city has been set
    Then the Weather face shows New York City

  Scenario: The settings page fills in a city
    Given the city is empty
    And the browser has internet access
    When I open the Weather drawer
    Then the page fills in a nearby city from my internet address
```
