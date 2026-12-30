#include <crails/sidekix.hpp>
#include <crails/sidekix/file_database.hpp>
#include <cassert>
#include <iostream>
#include <filesystem>
#include <set>

using namespace std;
using namespace Sidekix;

static const filesystem::path storage = filesystem::temp_directory_path() / "crails-sidekix-test";

SideTaskDatabase* SideTaskDatabase::initialize()
{
  return new FileDatabase(storage);
}

int main()
{
  filesystem::remove_all(storage);
  auto* database = SideTaskDatabase::instance();
  const time_t now = time(nullptr);
  DataTree params, task, other, none;

  assert(!database->pop(none));

  // A task keeps its parameters, and is only taken once
  params["file"] = "video.mp4";
  const string uid = async_task("resize", params);

  assert(database->pending_tasks().size() == 1);
  assert(database->pop(task));
  assert(task[task_uid_param].as<string>() == uid);
  assert(task[task_type_param].as<string>() == "resize");
  assert(task["file"].as<string>() == "video.mp4");
  assert(!database->pop(none));

  // A scheduled task waits for its date
  const string later = schedule_task(now + 3600, "later");

  assert(database->pending_tasks().empty());
  assert(!database->pop(none));
  const string due = schedule_task(now - 60, "due");

  assert(database->pop(other));
  assert(other[task_uid_param].as<string>() == due);
  assert(!database->pop(none));

  // Several pending tasks are all handed out, each one once
  const set<string> uids{async_task("a"), async_task("b"), async_task("c")};
  set<string> taken;

  for (DataTree next ; database->pop(next) ; next = DataTree())
    assert(taken.insert(next[task_uid_param].as<string>()).second);
  assert(taken == uids);

  filesystem::remove_all(storage);
  cout << "OK" << endl;
  return 0;
}
