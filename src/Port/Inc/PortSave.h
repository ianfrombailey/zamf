// save files are written on a thread of their own: compressing and writing one takes the vita about 150 ms.
#pragma once

#include <functional>

// runs the jobs one after the other. a job returns whether it worked; one with afterSuccess set is dropped when the
// job before it failed.
void PortSave_Queue(std::function<bool()> job, bool afterSuccess);
// waits until every queued job is done. before anything reads or deletes the save files.
void PortSave_Wait();
