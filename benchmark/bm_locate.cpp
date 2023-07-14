//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 1/17/21.
//

#include <iostream>
#include <sys/stat.h>

#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include <hsi/HybridSelfIndex.h>

#include <bm_locate.h>

DEFINE_string(patterns, "", "Patterns file. (MANDATORY)");
DEFINE_string(data_dir, "./", "Data directory.");
DEFINE_string(data_name, "data", "Data file basename.");

DEFINE_int32(min_m, 4, "Minimum parameter M for HSIndex.");
DEFINE_int32(max_m, 32, "Maximum parameter M for HSIndex.");

DEFINE_bool(report_stats, false, "Report statistics for benchmark (mean, median, ...).");
DEFINE_int32(reps, 10, "Repetitions for the locate query benchmark.");
DEFINE_double(min_time, 0, "Minimum time (seconds) for the locate query micro benchmark.");

DEFINE_bool(print_result, false, "Execute benchmark that print results per index.");

class Factory {
 public:
  explicit Factory(std::string t_idx_dir) : idx_dir_{std::move(t_idx_dir)} {}

  struct Index {
    std::shared_ptr<hsi::HybridSelfIndex> idx;
    std::size_t size = 0;
  };

  Index make(std::size_t t_m) {
    auto it = indexes_.find(t_m);
    if (it != indexes_.end()) {
      return it->second;
    }

    Index index;
    auto idx_dir = idx_dir_ + std::to_string(t_m) + "_";
    index.idx = std::make_shared<hsi::HybridSelfIndex>(idx_dir.c_str());
    index.size = index.idx->sizeDS;

    indexes_[t_m] = index;

    return index;
  }

 private:
  std::string idx_dir_;

  std::map<std::size_t, Index> indexes_;
};

long filesize(const std::string &t_filename);

int main(int argc, char **argv) {
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_patterns.empty() || FLAGS_data_name.empty() || FLAGS_data_dir.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  // Query patterns
  auto patterns = ReadPatterns(FLAGS_patterns);

  // Indexes
  auto factory = std::make_shared<Factory>(FLAGS_data_dir + "/");
  auto n = filesize(FLAGS_data_dir + "/" + FLAGS_data_name);

  // Index builder
  auto make_index = [factory](const auto &tt_state) {
    auto idx = factory->make(tt_state.range(0));

    auto locate = [idx](auto ttt_pattern) {
      ulong n_occs;
      ulong *occs_raw = nullptr;
      idx.idx->locate((uchar *) ttt_pattern.c_str(), ttt_pattern.size(), &n_occs, &occs_raw);

      std::vector<std::size_t> occs;
      occs.reserve(n_occs);
      std::copy(occs_raw, occs_raw + n_occs, std::back_inserter(occs));

      delete[] occs_raw;
      return occs;
    };

    return std::make_pair(locate, idx.size);
  };

  LocateBenchmarkConfig locate_bm_config{FLAGS_report_stats, FLAGS_reps, FLAGS_min_time, FLAGS_print_result};
  // Benchmarks
  const std::string name = "H-Index";
  auto bms = RegisterLocateBenchmarks(name, make_index, patterns, n, locate_bm_config, true);
  // Index with sampling
  for (auto &bm : bms) {
    bm.second->RangeMultiplier(2)->Range(FLAGS_min_m, FLAGS_max_m);
  }

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}

long filesize(const std::string &t_filename) {
  struct stat stat_buf;
  int rc = stat(t_filename.c_str(), &stat_buf);
  return rc == 0 ? stat_buf.st_size : -1;
}
