// -*- Mode: c++; tab-width: 8; c-basic-offset: 2; indent-tabs-mode: nil -*-
// NOTE: the first line of this file sets up source code indentation rules
// for Emacs; it is also a hint to anyone modifying this file.

// Created   : Sun Oct 27 10:48:32 MDT 2019
// Copyright : Pavel Koshevoy
// License   : MIT -- http://www.opensource.org/licenses/mit-license.php

// aeyae:
#include "yae/utils/yae_ransac.h"
#include "yae/utils/yae_time.h"
#include "yae/utils/yae_utils.h"

// standard:
#include <fstream>
#include <inttypes.h>
#include <limits>

YAE_DISABLE_DEPRECATION_WARNINGS

// boost:
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>

YAE_ENABLE_DEPRECATION_WARNINGS

// shortcut:
using namespace yae;


BOOST_AUTO_TEST_CASE(yae_bitmask_width)
{
  BOOST_CHECK_EQUAL(0, bitmask_width(0));
  BOOST_CHECK_EQUAL(1, bitmask_width(1));
  BOOST_CHECK_EQUAL(2, bitmask_width(2));
  BOOST_CHECK_EQUAL(2, bitmask_width(3));
  BOOST_CHECK_EQUAL(12, bitmask_width(3 << 10));
  BOOST_CHECK_EQUAL(14, bitmask_width(0xFF << 6));
  BOOST_CHECK_EQUAL(64, bitmask_width(255ull + (255ull << 56)));
  BOOST_CHECK_EQUAL(57, bitmask_width(1ull << 56));
  BOOST_CHECK_EQUAL(32, bitmask_width(0xFFFFFFFF));
  BOOST_CHECK_EQUAL(64, bitmask_width(std::numeric_limits<uint64_t>::max()));
}


BOOST_AUTO_TEST_CASE(yae_get_po2_size)
{
  BOOST_CHECK(yae::get_po2_size(0) == 1);
  BOOST_CHECK(yae::get_po2_size(1) == 1);
  BOOST_CHECK(yae::get_po2_size(2) == 2);
  BOOST_CHECK(yae::get_po2_size(3) == 4);
  BOOST_CHECK(yae::get_po2_size(4) == 4);
  BOOST_CHECK(yae::get_po2_size(5) == 8);
  BOOST_CHECK(yae::get_po2_size(6) == 8);
  BOOST_CHECK(yae::get_po2_size(7) == 8);
  BOOST_CHECK(yae::get_po2_size(8) == 8);
  BOOST_CHECK(yae::get_po2_size(9) == 16);
  BOOST_CHECK(yae::get_po2_size(4095) == 4096);
  BOOST_CHECK(yae::get_po2_size(4096) == 4096);
}


BOOST_AUTO_TEST_CASE(yae_replace)
{
  std::string src = "  func_b                                :        1  call";
  std::string out = yae::replace(src, "  ", " ");
  BOOST_CHECK(out == " func_b : 1 call");
}


BOOST_AUTO_TEST_CASE(yae_ransac)
{
  std::vector<int> dataset(1000);

  // generate a dataset with 50% outliers:
  for (int i = 0, n = dataset.size(); i < n; ++i)
  {
    dataset[i] = (i % 2) ? 768 : i;
  }

  typedef yae::RANSAC<int> ransac_t;
  ransac_t::Median model;
  ransac_t::TSubSet bestfit;

  double fit_error_threshold = 1.0;
  double bestfit_err_avg =
    ransac_t(&dataset[0], dataset.size()).
    find_inliers(model, fit_error_threshold, bestfit);

  BOOST_CHECK(bestfit_err_avg < fit_error_threshold);
  model.reset(bestfit);

  int mean = int(model.median_ + 0.5);
  BOOST_CHECK(mean == 768);
}


BOOST_AUTO_TEST_CASE(yae_time_arithmetic)
{
  yae::TTime x0(2048, 48000);
  yae::TTime x1(6144, 48000);

  yae::TTime x0_mul_x1 = (x0 * x1);
  BOOST_CHECK(x0_mul_x1.base_ <= 48000);
  BOOST_CHECK(x0_mul_x1.get(48000) == 262);

  yae::TTime x1_div_x0 = x1 / x0;
  BOOST_CHECK(x1_div_x0.time_ == 3 && x1_div_x0.base_ == 1);

  yae::TTime x0_div_x1 = x0 / x1;
  BOOST_CHECK(x0_div_x1.time_ == 1 && x0_div_x1.base_ == 3);


  yae::TTime a(22276, 48000);
  yae::TTime b(164784, 48000);
  yae::TTime c(163200, 48000);
  std::size_t n = 10;
  std::size_t m = 10;

  yae::TTime t = (n * c + n * b - m * a) / (n * b + m * b);
  BOOST_CHECK(t.time_ == 76427 && t.base_ == 82392);

  yae::TTime t0(2246540, 48000);
  yae::TTime t1 = t0 + (a + b) + b * (t - yae::TTime(1, 1));
  BOOST_CHECK(t1.time_ == 2421670 && t1.base_ == 48000);
  BOOST_CHECK(t1.get(1000) == 50451);
}


BOOST_AUTO_TEST_CASE(yae_url_encode)
{
  std::string original =
    "/Volume/yaetv-hd/yaetv/07.01/"
    "Are You Being Served?/"
    "20261001-2203 07.01 Are You Being Served?.mpg";

  std::string encoded = yae::url_encode(original);
  BOOST_CHECK(encoded != original);

  // the encoded form must be safe as a URI path: no spaces, no '?',
  // '#' or '&' left unescaped:
  BOOST_CHECK(encoded.find(' ') == std::string::npos);
  BOOST_CHECK(encoded.find('?') == std::string::npos);
  BOOST_CHECK(encoded.find('#') == std::string::npos);
  BOOST_CHECK(encoded.find('&') == std::string::npos);

  std::string decoded = yae::url_decode(encoded);
  BOOST_CHECK(decoded == original);

  // exact escaping for the characters that broke thumbnails:
  BOOST_CHECK(yae::url_encode("A B?C") == "A%20B%3FC");

  // every escape must be exactly two hex digits, including low and
  // zero bytes: the value-based to_hex_uc() overload used to emit
  // "A" for 0x0A and "" for 0x00, corrupting adjacent characters:
  std::string ctrl;
  ctrl += 'A';
  ctrl += (char) 0x0A;  // \n
  ctrl += 'B';
  ctrl += (char) 0x00;  // NUL
  ctrl += 'C';
  ctrl += (char) 0x0F;
  ctrl += (char) 0x80;
  ctrl += (char) 0xFF;
  BOOST_CHECK(yae::url_encode(ctrl) == "A%0A" "B%00" "C%0F%80%FF");
  BOOST_CHECK(yae::url_decode(yae::url_encode(ctrl)) == ctrl);

  // a literal '%' in a file name must survive the round trip:
  std::string pct = "100% sure.mpg";
  BOOST_CHECK(yae::url_encode(pct) == "100%25%20sure.mpg");
  BOOST_CHECK(yae::url_decode(yae::url_encode(pct)) == pct);

  // RFC 3986 unreserved characters and '/' pass through untouched:
  BOOST_CHECK(yae::url_encode("a-z0.9_A~z/B") == "a-z0.9_A~z/B");
}


BOOST_AUTO_TEST_CASE(yae_to_sfm)
{
  // SFM (mapposix, SMB3 default): characters legal on macos and illegal
  // on windows are remapped into unicode Private Use Area;
  // U+F000 .. U+F03F encode as UTF-8 EF 80 80 .. BF:

  // the regression case -- a "?" at the end of a title,
  // as in "Are You Being Served?.mp4":
  BOOST_CHECK(to_sfm("Are You Being Served?.mp4") ==
              "Are You Being Served\xEF\x80\xA5.mp4"); // U+F025 '?'

  BOOST_CHECK(to_sfm("a\"b") == "a\xEF\x80\xA0" "b"); // U+F020 '"'
  BOOST_CHECK(to_sfm("a*b") == "a\xEF\x80\xA1" "b"); // U+F021 '*'
#ifdef _WIN32
  // a: specifies the drive letter on windows:
  BOOST_CHECK(to_sfm("a:b") == "a:b");
#else
  BOOST_CHECK(to_sfm("a:b") == "a\xEF\x80\xA2" "b"); // U+F022 ':'
#endif
  BOOST_CHECK(to_sfm("a<b") == "a\xEF\x80\xA3" "b"); // U+F023 '<'
  BOOST_CHECK(to_sfm("a>b") == "a\xEF\x80\xA4" "b"); // U+F024 '>'
  BOOST_CHECK(to_sfm("a|b") == "a\xEF\x80\xA7" "b"); // U+F027 '|'
#ifndef _WIN32
  // a backslash is a regular character in a posix filename:
  BOOST_CHECK(to_sfm("a\\b") == "a\xEF\x80\xA6" "b"); // U+F026 '\'
#endif

  // trailing space and period are only mapped at the end of a name:
  BOOST_CHECK(to_sfm("file.") == "file\xEF\x80\xA9"); // U+F029 '.'
  BOOST_CHECK(to_sfm("file ") == "file\xEF\x80\xA8"); // U+F028 ' '
  BOOST_CHECK(to_sfm("file.name") == "file.name"); // '.' not trailing
  BOOST_CHECK(to_sfm("file .name") == "file .name"); // ' ' not trailing

  // ASCII control codes [0x01, 0x1F] --> U+F001 .. U+F01F:
  BOOST_CHECK(to_sfm(std::string("a\x01" "b")) == "a\xEF\x80\x81" "b");
  BOOST_CHECK(to_sfm(std::string("a\x1F" "b")) == "a\xEF\x80\x9F" "b");

  // legal names pass through unchanged, including UTF-8 text:
  BOOST_CHECK(to_sfm("Caf\xC3\xA9.mp4") == "Caf\xC3\xA9.mp4"); // 'e acute'
  BOOST_CHECK(to_sfm("") == "");

  // absolute paths keep their root -- regression: appending "\\" for the
  // root component produced a literal "\/" prefix on posix:
  BOOST_CHECK(to_sfm("/a?b") == "/a\xEF\x80\xA5" "b");

  // the mapping is encode-only: already encoded private use characters
  // are not touched, so to_sfm is idempotent -- this is what makes it
  // safe to re-apply to_sfm to a path that is partially encoded:
  std::string sfm = to_sfm("Served?. (Special): Episode|1.ts");
  BOOST_CHECK(to_sfm(sfm) == sfm);
}


BOOST_AUTO_TEST_CASE(yae_to_sfu)
{
  // SFU (mapchars, legacy Services for Unix):
  // direct 0xF000 + ASCII offset, no trailing and no control mappings:
  BOOST_CHECK(to_sfu("Are You Being Served?.mp4") ==
              "Are You Being Served\xEF\x80\xBF.mp4"); // U+F03F '?'

#ifdef _WIN32
  // a: specifies the drive letter on windows:
  BOOST_CHECK(to_sfu("a:b") == "a:b");
#else
  BOOST_CHECK(to_sfu("a:b") == "a\xEF\x80\xBA" "b"); // U+F03A ':'
#endif
  BOOST_CHECK(to_sfu("a*b") == "a\xEF\x80\xAA" "b"); // U+F02A '*'
  BOOST_CHECK(to_sfu("a<b") == "a\xEF\x80\xBC" "b"); // U+F03C '<'
#ifndef _WIN32
  // '\' is a path separator for fs::path on windows:
  BOOST_CHECK(to_sfu("a\\b") == "a\xEF\x81\x9C" "b"); // U+F05C '\'
#endif
  BOOST_CHECK(to_sfu("a|b") == "a\xEF\x81\xBC" "b"); // U+F07C '|'

  // SFM maps to sequential U+F020+ codes, SFU to 0xF000 + ASCII,
  // so the two encodings never agree:
  BOOST_CHECK(to_sfm("a*b") != to_sfu("a*b"));

  // path separators are components of fs::path and are never mapped:
#ifndef _WIN32
  BOOST_CHECK(to_sfu("a/b") == "a/b");
#else
  BOOST_CHECK(to_sfu("a/b") == "a\\b");
#endif

  // no trailing period or space mapping:
  BOOST_CHECK(to_sfu("file.") == "file.");
  BOOST_CHECK(to_sfu("file ") == "file ");

  // no control character mapping:
  BOOST_CHECK(to_sfu(std::string("a\x01" "b")) == std::string("a\x01" "b"));

  // encode-only and idempotent:
  std::string sfu = to_sfu("Served?.ts");
  BOOST_CHECK(to_sfu(sfu) == sfu);
}


BOOST_AUTO_TEST_CASE(yae_get_legal_path)
{
  std::string exe_folder_path_utf8;
  BOOST_REQUIRE(yae::get_current_executable_folder(exe_folder_path_utf8));

  // NOTE: keep test files local to the test executable,
  // the way test_yae_wav_file.cpp does:
  fs::path dir = fs::path(exe_folder_path_utf8) / "test-get-legal-path";
  fs::remove_all(dir);
  fs::create_directories(dir);

  // get_legal_path is identity for a path that either exists as-is
  // or has no encoded variant on disk:
  std::string plain = (dir / "nonexistent.ts").string();
  BOOST_CHECK(get_legal_path(plain) == plain);

  // NOTE: use c_str() for ofstream ctor: ofstream(const std::string &)
  // is c++11 and absent from the 10.4 sdk libstdc++:
  { std::ofstream f((dir / "exists.ts").string().c_str()); f << "x"; }
  std::string exists = (dir / "exists.ts").string();
  BOOST_CHECK(get_legal_path(exists) == exists);

#ifndef _WIN32
  // NOTE: the on-disk fallback is only exercised on posix: the raw
  // name with '?' cannot exist on a windows filesystem, and creating
  // a file whose name contains utf-8 private use area characters via
  // narrow std::ofstream would go through the windows active code
  // page rather than utf-8. The string mappings themselves are
  // tested on all platforms above.
  {
    // when only the SFM-encoded file exists, the raw path resolves to it:
    std::string raw = (dir / "Are You Being Served?.ts").string();
    std::string sfm = to_sfm(raw);
    { std::ofstream f(sfm.c_str()); f << "x"; }
    BOOST_CHECK(get_legal_path(raw) == sfm);

    // an already encoded path is stable:
    BOOST_CHECK(get_legal_path(sfm) == sfm);
  }
  {
    // when neither raw nor SFM exist but the SFU-encoded file does,
    // the path resolves to the SFU variant:
    std::string raw = (dir / "Are You Being Served?.mp4").string();
    std::string sfu = to_sfu(raw);
    { std::ofstream f(sfu.c_str()); f << "x"; }
    BOOST_CHECK(get_legal_path(raw) == sfu);
  }
  {
    // when the raw file exists it wins over the encoded variants:
    std::string raw = (dir / "Are You Being Served?.m4v").string();
    { std::ofstream a(to_sfm(raw).c_str()); a << "x"; }
    { std::ofstream b(raw.c_str()); b << "x"; }
    BOOST_CHECK(get_legal_path(raw) == raw);
  }
#endif

  fs::remove_all(dir);
}


BOOST_AUTO_TEST_CASE(yae_to_hex_width)
{
  // the value-based to_hex() must encode the bytes of the given data,
  // always sizeof(TData) * 2 zero-padded digits, never the minimally
  // printed numeric value ("a" for 0x0A, "" for 0):
  BOOST_CHECK(yae::to_hex((uint8_t) 0x0A) == "0a");
  BOOST_CHECK(yae::to_hex_uc((uint8_t) 0x0A) == "0A");
  BOOST_CHECK(yae::to_hex((uint8_t) 0x00) == "00");
  BOOST_CHECK(yae::to_hex_uc((uint8_t) 0xFF) == "FF");

  BOOST_CHECK(yae::to_hex((uint16_t) 0x000F) == "000f");
  BOOST_CHECK(yae::to_hex<uint16_t>(0x1FFF) == "1fff");
  BOOST_CHECK(yae::to_hex_uc((uint16_t) 0x0000) == "0000");

  BOOST_CHECK(yae::to_hex((uint32_t) 0xDEADBEEF) == "deadbeef");
  BOOST_CHECK(yae::to_hex((uint32_t) 0x00000001) == "00000001");

  // for a single byte, value-based form agrees with the buffer-based
  // overload (which is byte-order agnostic only for 1-byte buffers):
  uint8_t b = 0x0F;
  BOOST_CHECK(yae::to_hex_uc(b) == yae::to_hex_uc(&b, sizeof(b)));
}
