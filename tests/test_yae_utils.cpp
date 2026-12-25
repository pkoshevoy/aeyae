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
#include <inttypes.h>
#include <limits>

YAE_DISABLE_DEPRECATION_WARNINGS

// boost:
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
