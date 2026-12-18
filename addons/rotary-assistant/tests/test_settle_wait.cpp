#include "../src/settle_wait.h"
#include <cassert>
#include <iostream>

using rotary_settle::Decision;
using rotary_settle::Wait;

int main() {
 Wait wait;
 const auto ready=[&](uint64_t now){return wait.beforeMark(now,true,false,true,false,false);};

 // Without an observed motion, or with the feature disabled, leave scheduling native.
 assert(ready(100)==Decision::Advance);
 wait.moved(0);
 assert(ready(101)==Decision::Advance);

 wait.moved(500);
 assert(wait.beforeMark(1000,true,false,false,false,false)==Decision::Hold);
 assert(ready(1100)==Decision::Hold);
 assert(ready(1599)==Decision::Hold);
 assert(ready(1600)==Decision::Advance);
 assert(ready(1601)==Decision::Advance);

 // A new movement, or loss of idle, requires a full interval at rest.
 wait.moved(500);
 assert(ready(2000)==Decision::Hold);
 assert(wait.beforeMark(2400,true,false,false,false,false)==Decision::Hold);
 assert(ready(2500)==Decision::Hold);
 assert(ready(2999)==Decision::Hold);
 assert(ready(3000)==Decision::Advance);

 wait.moved(500);
 assert(ready(4000)==Decision::Hold);
 assert(wait.beforeMark(4200,true,false,true,true,false)==Decision::AcknowledgePause);
 assert(wait.beforeMark(5000,true,false,true,false,true)==Decision::Hold);
 assert(ready(5100)==Decision::Hold);
 assert(ready(5599)==Decision::Hold);
 assert(ready(5600)==Decision::Advance);

 // Stop takes precedence even if Pause is pending or the delay has elapsed.
 wait.moved(500);
 assert(ready(6000)==Decision::Hold);
 assert(wait.beforeMark(6600,true,true,true,true,false)==Decision::Advance);
 assert(!wait.tracking());

 // A disconnected/replaced controller or open door aborts the held work,
 // even if the condition clears before the next native tick.
 wait.moved(500);
 assert(ready(7000)==Decision::Hold);
 assert(wait.beforeMark(7050,false,false,false,false,false)==Decision::Abort);
 assert(ready(8000)==Decision::Abort);
 wait={}; // Native window closed or job ended.
 assert(ready(8100)==Decision::Advance);
 wait.moved(100);
 assert(ready(9000)==Decision::Hold);
 assert(ready(9100)==Decision::Advance);

 std::cout<<"PASS: rotary settling, full idle interval, pause/resume, Stop and session cancellation\n";
}
