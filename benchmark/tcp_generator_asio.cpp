#include <cstdlib>
#include <exception>
#include <functional>
#include <future>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include <common/log.hpp>
#include <common/program_options.hpp>
#include <common/thread_affinity.hpp>

#include <generator/config.hpp>
#include <generator/result.hpp>
#include <generator/time.hpp>
#include <generator/worker.hpp>

namespace benchmark {

worker_result run_worker(worker_config cfg, std::stop_source& stop_source) try {
	set_thread_affinity(cfg.cpu);
	worker instance(std::move(cfg));
	return instance.run(stop_source.get_token());
} catch (...) {
	if (stop_source.request_stop()) {
		throw;
	}
	return {};
}

inline benchmark_result run(const config& cfg) {
	const auto worker_configs = cfg.split();
	std::stop_source stop_source;

	std::vector<std::future<worker_result>> workers;
	workers.reserve(worker_configs.size());

	for (const auto& worker_cfg : worker_configs) try {
		workers.push_back(std::async(std::launch::async, run_worker, worker_cfg, std::ref(stop_source)));
	} catch (...) {
		stop_source.request_stop();
		throw;
	}

	std::vector<worker_result> results;
	results.reserve(workers.size());
	for (auto& worker : workers) {
		results.emplace_back(worker.get());
	}

	return benchmark_result::merge(std::move(results));
}

} // namespace benchmark

int main(int argc, char** argv) try {
	using namespace benchmark;

	po::options_description options("Benchmark options");
	options.add_options()
		("help,h", "show available options")
		("send-count"    , po::value<size_t>()->default_value(100)              , "messages to send")
		("send-payload"  , po::value<size_t>()->default_value(64)               , "payload bytes")
		("batch-size"    , po::value<size_t>()->default_value(16)               , "max messages per socket per turn")
		("send-rate"     , po::value<double>()->default_value(0.0)              , "messages per seco nd")
		("clients-count" , po::value<size_t>()->default_value(1)                , "number of clients ")
		("addr"          , po::value<std::string>()->default_value("127.0.0.1") , "server IPv4 address")
		("port"          , po::value<uint16_t>()->default_value(8888)           , "server TCP port")
		("startup-window", po::value<milliseconds_t::rep>()->default_value(5000), "initialization window in milliseconds")
		("cpus"          , po::value<std::vector<uint16_t>>()->multitoken()     , "CPU IDs separated by spaces")
		("report-json"   , po::value<std::string>()                             , "path to write JSON run report");

	const auto values = parse_options(argc, argv, options);
	if (values.count("help")) {
		print_help(options);
		return EXIT_SUCCESS;
	}

	const auto cfg = config::parse(values);
	INFO("#-config------------------#");
	INFO("send-count     : {}", cfg.send_count);
	INFO("send-payload   : {}", cfg.send_payload);
	INFO("batch-size     : {}", cfg.batch_size);
	INFO("send-rate      : {}", cfg.send_rate);
	INFO("clients-count  : {}", cfg.clients_count);
	INFO("addr           : {}", cfg.addr.to_string());
	INFO("port           : {}", cfg.port);
	INFO("cpus           : {}", cfg.cpus);
	INFO("startup-window : {} ms", cfg.startup_window.count());

	const auto result = run(cfg);
	const auto& samples = result.samples();
	INFO("#-metrics-----------------#");
	INFO("received          : {}", samples.size());
	INFO("missed            : {}", result.metrics().missed);
	INFO("buffer-starvation : {}", result.metrics().buffer_starvation);
	INFO("full-queue-skips  : {}", result.metrics().full_queue_skips);
	INFO("actual-rate       : {:.2f} msg/s", result.actual_rate());

	INFO("#-latency-----------------#");
	INFO("min      : {}", as_ns(samples.min()));
	INFO("max      : {}", as_ns(samples.max()));
	INFO("p50      : {}", as_ns(samples.get_percentile<p50>()));
	INFO("p90      : {}", as_ns(samples.get_percentile<p90>()));
	INFO("p95      : {}", as_ns(samples.get_percentile<p95>()));
	INFO("p99      : {}", as_ns(samples.get_percentile<p99>()));
	INFO("p99.9    : {}", as_ns(samples.get_percentile<p99_9>()));
	INFO("p99.99   : {}", as_ns(samples.get_percentile<p99_99>()));
	INFO("p99.999  : {}", as_ns(samples.get_percentile<p99_999>()));
	INFO("p99.9999 : {}", as_ns(samples.get_percentile<p99_9999>()));
	if (values.count("report-json")) {
		result.dump_json(fs::path{values["report-json"].as<std::string>()});
	}
	return result.metrics().missed == 0
		? EXIT_SUCCESS
		: EXIT_FAILURE;
} catch (const std::exception& e) {
	WARN("failed with error: {}", e.what());
	return EXIT_FAILURE;
}
