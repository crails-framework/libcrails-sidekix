#ifndef  SIDEKIX_TEST_DATABASE_HPP
# define SIDEKIX_TEST_DATABASE_HPP

# include "database.hpp"
# include <crails/datatree.hpp>
# include <crails/utils/random_string.hpp>
# include <map>
# include <functional>

namespace Sidekix
{
  namespace Tests
  {
    class Database : public ::Sidekix::SideTaskDatabase
    {
      mutable std::map<std::string, std::vector<DataTree>> tasks;
    public:
      std::time_t current_timestamp = 0;
      using ::Sidekix::SideTaskDatabase::schedule;

      std::vector<std::string> pending_tasks() const override
      {
        using namespace std;
        vector<string> result;
        each_task([this, &result](const string&, const DataTree& params)
        {
          Data run_at = params[Sidekix::run_at_param];

          if (!run_at.exists() || run_at.as<time_t>() < current_timestamp)
            result.push_back(params[Sidekix::task_uid_param]);
        });
        return result;
      }

      bool take(const std::string& id, DataTree& task_data) const override
      {
        for (auto& [name, list] : tasks)
        {
          for (auto it = list.begin() ; it != list.end() ; ++it)
          {
            if ((*it)[Sidekix::task_uid_param].template defaults_to<std::string>("") == id)
            {
              task_data = *it;
              list.erase(it);
              return true;
            }
          }
        }
        return false;
      }

      bool pop(DataTree& task_data) const override
      {
        auto pending = pending_tasks();
        if (pending.size() > 0)
          return take(*pending.begin(), task_data);
        return false;
      }

      std::string schedule(const std::string& name, Data params) const override
      {
        using namespace std;
        string   uid      = Crails::generate_random_string("abcdefghijklmnopqrstwxyz0123456789", 10);
        DataTree task;

        task.as_data().merge(params);
        task[Sidekix::task_uid_param] = uid;
        task[Sidekix::task_type_param] = name;
        tasks[name].push_back(task);
        return uid;
      }

      void each_task(std::function<void(const std::string&,const DataTree&)> callback) const
      {
        for (auto it = tasks.begin() ; it != tasks.end() ; ++it)
        {
          for (auto task_data = it->second.begin() ; task_data != it->second.end() ; ++task_data)
            callback(it->first, *task_data);
        }
      }

      std::size_t count(const std::string& name) const
      {
        auto task_store = tasks.find(name);

        return task_store == tasks.end() ? 0 : task_store->second.size();
      }

      bool has_task(const std::string& name) const { return count(name) > 0; }

      bool scheduled_at(const std::string& name, std::time_t timestamp)
      {
        bool result = false;

        each_task([&result, name, timestamp](const std::string& entry, const DataTree& params)
        {
          if (!result && entry == name)
            result = params[Sidekix::run_at_param].defaults_to<std::time_t>(0) == timestamp;
        });
        return result;
      }
    };
  }
}

#endif
