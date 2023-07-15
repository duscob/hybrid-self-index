//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 1/17/21.
//

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstring>
#include <sys/stat.h>
#include <memory>

#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include <hsi/compute_lz77.hpp>
#include <hsi/HybridSelfIndex.h>

DEFINE_string(data, "", "Data file. (MANDATORY)");
DEFINE_int32(min_m, 4, "Minimum parameter M for HSIndex.");
DEFINE_int32(max_m, 32, "Maximum parameter M for HSIndex.");

#ifndef W64 // 8 Bytes
#define W64 64
#endif
#ifndef WW64 // 16 Bytes
#define WW64 128
#endif
#ifndef BW64
#define BW64 6
#endif

typedef uint8_t char_type;
typedef uint64_t text_offset_type;
typedef std::pair<text_offset_type, text_offset_type> pair_type;

void SetupDefaultCounters(benchmark::State &t_state) {
  t_state.counters["n"] = 0;
  t_state.counters["z"] = 0;
  t_state.counters["s"] = 0;
  t_state.counters["r'"] = 0;
  t_state.counters["mr'"] = 0;
}

// Benchmark Warm-up
static void BM_WarmUp(benchmark::State &t_state) {
  for (auto _ : t_state) {
    std::vector<int> empty_vector(1000000, 0);
  }

  SetupDefaultCounters(t_state);
}
BENCHMARK(BM_WarmUp);

FILE *file_open(const std::string &filename, const std::string &mode);

uint64_t file_size(const std::string &filename);

inline bool file_exists(const std::string &name);

template<typename value_type>
void read_from_file(value_type *dest, uint64_t length, FILE *f);

template<typename value_type>
void read_from_file(value_type *dest, uint64_t length, const std::string &fname);

template<typename char_type, typename text_offset_type>
void store_lz77(std::vector<std::pair<text_offset_type, text_offset_type> > &parsing, ulong nT, char *fileStore);

template<typename char_type, typename text_offset_type>
char_type *decode_lz77(uint64_t text_length, std::vector<std::pair<text_offset_type, text_offset_type> > &parsing);

auto BM_BuildLZ77Parsing = [](benchmark::State &t_state, const auto &t_data_path, const auto &t_parser_filename) {
  uint64_t text_length = 0;
  char_type *text = nullptr;

  std::vector<pair_type> parsing;

  for (auto _ : t_state) {
    delete[] text;

    text_length = file_size(t_data_path);
    text = new char_type[text_length];
    read_from_file(text, text_length, t_data_path);

    // Compute LZ77 parsing.
    parsing.clear();
    hsi::compute_lz77(text, text_length, parsing);
  }

  // Store LZ77 to file.
  char fileStore[400];
  strcpy(fileStore, t_parser_filename);
  store_lz77<char_type, text_offset_type>(parsing, text_length, fileStore);

  // Verify parsing.
  auto *decoded_text = decode_lz77<char_type, text_offset_type>(text_length, parsing);
  if (!std::equal(text, text + text_length, decoded_text)) {
    fprintf(stderr, "FAILED!\n");
    std::exit(EXIT_FAILURE);
  } else {
    fprintf(stderr, "OK\n");
  }

  // Clean up.
  delete[] decoded_text;
  delete[] text;

  SetupDefaultCounters(t_state);
  t_state.counters["n"] = text_length;
  t_state.counters["z"] = parsing.size();
};

auto BM_BuildHSIndex = [](benchmark::State &t_state, const auto &t_parser_filename, const auto &t_out_dir) {
  std::size_t m = t_state.range(0); // Sampling size

  auto out_dir = t_out_dir + std::to_string(m) + "_";
  std::string hsi_filename = "selfHI.hsi";
  if (file_exists(out_dir + hsi_filename)) {
    t_state.SkipWithMessage("The index already exists!");
    return;
  }

  for (auto _ : t_state) {
    auto idx = std::make_unique<hsi::HybridSelfIndex>(t_parser_filename, m, out_dir.c_str());

    // Store HSI
    idx->saveStructure();
  }

  SetupDefaultCounters(t_state);
};

int main(int argc, char **argv) {
  gflags::SetUsageMessage("This program calculates the ri items for the given text.");
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_data.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  std::string data_path = FLAGS_data;
  char parser_filename[] = "parser.lz77";
  char out_dir[] = "./";

  if (!file_exists(parser_filename)) {
    benchmark::RegisterBenchmark("LZ77-Parsing", BM_BuildLZ77Parsing, data_path, parser_filename);
  }

  benchmark::RegisterBenchmark("H-Index", BM_BuildHSIndex, parser_filename, out_dir)
      ->RangeMultiplier(2)
      ->Range(FLAGS_min_m, FLAGS_max_m);

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}

inline bool file_exists(const std::string &name) {
  struct stat buffer;
  return (stat(name.c_str(), &buffer) == 0);
}

FILE *file_open(const std::string &filename, const std::string &mode) {
  FILE *f = fopen(filename.c_str(), mode.c_str());
  if (f == nullptr) {
    perror(filename.c_str());
    std::exit(EXIT_FAILURE);
  }
  return f;
}

uint64_t file_size(const std::string &filename) {
  FILE *f = file_open(filename, "r");
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  if (size < 0) {
    perror(filename.c_str());
    std::exit(EXIT_FAILURE);
  }
  fclose(f);
  return (uint64_t) size;
}

template<typename value_type>
void read_from_file(value_type *dest, uint64_t length, FILE *f) {
  uint64_t fread_ret = fread(dest, sizeof(value_type), length, f);
  if (fread_ret != length) {
    fprintf(stderr, "\nError: fread failed.\n");
    std::exit(EXIT_FAILURE);
  }
}

template<typename value_type>
void read_from_file(value_type *dest, uint64_t length, const std::string &fname) {
  FILE *f = file_open(fname, "r");
  read_from_file<value_type>(dest, length, f);
  fclose(f);
}

// set the number x as a bitstring sequence in *A. In the range of bits [ini, .. ini+len-1] of *A. Here x has len bits
void setNum64(ulong *A, ulong ini, uint len, ulong x) {
  ulong i = ini >> BW64, j = ini - (i << BW64);

  if ((j + len) > W64) {
    ulong myMask = ~(~0ul >> j);
    A[i] = (A[i] & myMask) | (x >> (j + len - W64));
    myMask = ~0ul >> (j + len - W64);
    A[i + 1] = (A[i + 1] & myMask) | (x << (WW64 - j - len));
  } else {
    ulong myMask = (~0ul >> j) ^ (~0ul << (W64 - j - len)); // XOR: 1^1=0^0=0; 0^1=1^0=1
    A[i] = (A[i] & myMask) | (x << (W64 - j - len));
  }
}

template<typename char_type, typename text_offset_type>
void store_lz77(std::vector<std::pair<text_offset_type, text_offset_type> > &parsing, ulong nT, char *fileStore) {
  uint64_t n_phrases = parsing.size();
  uint64_t pos, len, MAX_len, MAX_pos, i;
  uint lg_n, lg_len;

  fprintf(stderr, "\nTo Store Dictionary:\n");
  MAX_len = MAX_pos = 0;
  for (i = 0; i < n_phrases; ++i) {
    pos = parsing[i].first;
    len = parsing[i].second;
    //fprintf(stderr, "(%lu,%lu) ", pos, len);
    if (pos > MAX_pos)
      MAX_pos = pos;
    if (len > MAX_len)
      MAX_len = len;
  }
  lg_n = 1 + (uint) (log(MAX_pos) / log(2));
  lg_len = 1 + (uint) (log(MAX_len) / log(2));

  fprintf(stderr, "\nlg_n = %d, MAX_len = %lu, lg_len = %d \n", lg_n, MAX_len, lg_len);

  ulong size_ARR_POS = n_phrases * lg_n / (8 * sizeof(ulong));        // number of (ulong) cells for ARR_POS
  if ((n_phrases * lg_n) % (8 * sizeof(ulong)))
    size_ARR_POS++;
  auto ARR_POS = std::make_unique<ulong[]>(size_ARR_POS);

  ulong size_ARR_LEN = n_phrases * lg_len / (8 * sizeof(ulong));
  if ((n_phrases * lg_len) % (8 * sizeof(ulong)))
    size_ARR_LEN++;
  auto ARR_LEN = std::make_unique<ulong[]>(size_ARR_LEN);

  fprintf(stderr, "\n\nStoring Dictionary of %lu phrases\n", n_phrases);

  for (i = 0; i < n_phrases; ++i) {
    pos = parsing[i].first;
    len = parsing[i].second;
    setNum64(ARR_POS.get(), (ulong) i * lg_n, lg_n, pos);
    setNum64(ARR_LEN.get(), (ulong) i * lg_len, lg_len, len);
    //fprintf(stderr, "(%lu, %lu) ", pos, len);
  }

  fprintf(stderr, "\nSave data structure in file %s\n", fileStore);

  fprintf(stderr, "\n n_phrases = %lu\n", n_phrases);
  std::ofstream os(fileStore, std::ofstream::binary);
  os.write((const char *) &nT, sizeof(ulong));
  os.write((const char *) &n_phrases, sizeof(uint64_t));    // number of factors
  os.write((const char *) &lg_n, sizeof(uint));
  os.write((const char *) &lg_len, sizeof(uint));
  os.write((const char *) ARR_POS.get(), size_ARR_POS * sizeof(ulong));
  os.write((const char *) ARR_LEN.get(), size_ARR_LEN * sizeof(ulong));
  os.close();
}

template<typename char_type, typename text_offset_type>
char_type *decode_lz77(uint64_t text_length, std::vector<std::pair<text_offset_type, text_offset_type> > &parsing) {
  uint64_t n_phrases = parsing.size();
  char_type *text = new char_type[text_length];
  uint64_t j = 0;
  for (uint64_t i = 0; i < n_phrases; ++i) {
    uint64_t pos = parsing[i].first;
    uint64_t len = parsing[i].second;
    if (len == 0) text[j++] = (char_type) pos;
    else {
      for (uint64_t t = 0; t < len; ++t)
        text[j + t] = text[pos + t];
      j += len;
    }
  }
  return text;
}