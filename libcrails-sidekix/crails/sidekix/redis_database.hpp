#ifndef  SIDEKIX_REDIS_DATABASE_HPP
# define SIDEKIX_REDIS_DATABASE_HPP

# include "database.hpp"
# include <crails/redis/connection.hpp>
# include <crails/utils/random_string.hpp>
# include <chrono>

namespace Sidekix
{
  class RedisDatabase : public SideTaskDatabase
  {
    typedef Crails::Redis::SortedList<std::string, Crails::Redis::Connection> List;

    Crails::Redis::Connection connection;
    std::string storage_key;
    mutable List task_list;
  public:
    RedisDatabase(const std::string& database = "", const std::string& key = "") :
      connection(database),
      storage_key(key.length() == 0 ? "sidekix-task" : key),
      task_list(connection.make_sorted_list<std::string>(storage_key))
    {
    }

  private:
    std::vector<std::string> pending_tasks() const override
    {
      using namespace std;
      vector<string> results, uids;
      auto timestamp = chrono::system_clock::to_time_t(chrono::system_clock::now());

      task_list.copy(results, 0, timestamp);
      for (const string& entry : results)
      {
        DataTree peek;
        peek.from_json(entry);
        uids.push_back(peek[Sidekix::task_uid_param].as<string>());
      }
      return uids;
    }

    bool take(const std::string&, DataTree& task_data) const override
    {
      throw boost_ext::runtime_error("Sidekix::RedisDatabase does not support `take`");
    }

    bool pop(DataTree& task_data) const override
    {
      // Scores are the dates at which tasks are due
      const sw::redis::BoundedInterval<double> due(
        0, std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()), sw::redis::BoundType::CLOSED);
      std::vector<std::string> results;

      connection->zrangebyscore(storage_key, due, sw::redis::LimitOptions{0, 16}, std::back_inserter(results));
      for (const std::string& entry : results)
      {
        if (connection->zrem(storage_key, entry)) // unless another worker took it
        {
          task_data.from_json(entry);
          return true;
        }
      }
      return false;
    }

    std::string schedule(const std::string& name, Data params) const override
    {
      using namespace std;
      auto timestamp = chrono::system_clock::to_time_t(chrono::system_clock::now());

      return schedule(timestamp, name, params);
    }

    std::string schedule(std::time_t timestamp, const std::string& name, Data params) const override
    {
      using namespace std;
      string uid = Crails::generate_random_string("abcdefghijklmnopqrstwxyz0123456789", 10);

      params[Sidekix::task_uid_param] = uid;
      params[Sidekix::task_type_param] = name;
      task_list.emplace(params.to_json(), timestamp);
      return uid;
    }
  };
}

#endif
