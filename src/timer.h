#ifndef TIMER_H
#define TIMER_H
#include "controller.h"

#define TIMER_PRESCALER 4
#define NUMBER_OF_TIMERS_4 4
#define NUMBER_OF_TIMERS_3 6

typedef bool (Controller::*ControllerCallback) (void);

typedef enum TimerMode {
  SINGLE_SHOT = 1,
  REPEATED = 2
} TimerMode;

class Timer {
  private:
    int id;
    int base;
    int duration;
    int lastTimestamp;
    TimerMode mode;
    Controller *controller;
    ControllerCallback callback;
    bool started;
    bool used;

  public:
    Timer(int id, int base);

    int getLastTimestamp();
    void setLastTimestamp(int lastTimestamp);
    void setMode(TimerMode mode);
    void setCallback(ControllerCallback callback, Controller* controller);
    void update(int duration, int timestamp);
    void update(int duration);
    void start();
    void start(int timestamp);
    void stop();
    bool isStarted();
    bool isUsed();
    ControllerCallback getCallback();
    Controller* getController();
    TimerMode getMode();
    int getDuration();
    void setUsed(bool used);
    void release();
    int getId();
};


class TimerModule {
	public:
    Timer* timers[NUMBER_OF_TIMERS_4 + NUMBER_OF_TIMERS_3];

		static TimerModule *instance;

    TimerModule();
    uint32_t getTimestamp();
    Timer* getTimer();
    void releaseTimer(Timer* timer);
};
#endif
