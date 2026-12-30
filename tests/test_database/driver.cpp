#include <crails/sidekix.hpp>
#include <crails/sidekix/test_database.hpp>
#include <cassert>
#include <iostream>

using namespace std;
using namespace Sidekix;

SideTaskDatabase* SideTaskDatabase::initialize()
{
  return new Tests::Database;
}

int main()
{
  auto& database = static_cast<Tests::Database&>(*SideTaskDatabase::instance());
  DataTree params, task, none;

  // Scheduled tasks are recorded
  params["file"] = "video.mp4";
  const string uid = async_task("resize", params);
  async_task("resize");

  assert(database.has_task("resize"));
  assert(database.count("resize") == 2);
  assert(database.count("other") == 0);
  assert(database.pending_tasks().size() == 2);

  // A taken task comes with its parameters, and leaves the database
  assert(database.take(uid, task));
  assert(task[task_uid_param].as<string>() == uid);
  assert(task[task_type_param].as<string>() == "resize");
  assert(task["file"].as<string>() == "video.mp4");
  assert(!database.take(uid, none));
  assert(database.count("resize") == 1);
  assert(database.pop(none));
  assert(!database.pop(none));

  // A scheduled task waits until the test moves the clock past its date
  schedule_task(static_cast<time_t>(1000), "later");

  assert(database.scheduled_at("later", 1000));
  assert(database.pending_tasks().empty());
  database.current_timestamp = 1001;
  assert(database.pop(task));
  assert(task[task_type_param].as<string>() == "later");
  assert(!database.has_task("later"));

  cout << "OK" << endl;
  return 0;
}
