// -*- Mode: c++; tab-width: 8; c-basic-offset: 2; indent-tabs-mode: nil -*-
// NOTE: the first line of this file sets up source code indentation rules
// for Emacs; it is also a hint to anyone modifying this file.

// Created   : Mon May 25 19:50:14 PDT 2015
// Copyright : Pavel Koshevoy
// License   : MIT -- http://www.opensource.org/licenses/mit-license.php

#ifndef YAE_LOG_H_
#define YAE_LOG_H_

// aeyae:
#include "yae/api/yae_api.h"
#include "yae/api/yae_shared_ptr.h"

// standard:
#include <map>
#include <sstream>
#include <string>


namespace yae
{
  // forward declarations:
  struct IMessageCarrier;

  //----------------------------------------------------------------
  // TLog
  //
  // A thread-safe message logger supporting message delivery
  // via multiple carriers.
  //
  struct YAE_API TLog
  {
    enum TPriority
    {
      kInvalid = -1,
      kDebug   = 0,
      kInfo    = 1,
      kWarning = 2,
      kError   = 3
    };


    TLog(const std::string & carrierId = std::string(),
         IMessageCarrier * carrier = NULL);

    ~TLog();

#if __cplusplus < 201103L
  private:
    TLog(const TLog &);
    TLog & operator = (const TLog &);
  public:
#else
    TLog(TLog &&) = delete;
    TLog(const TLog &) = delete;
    TLog & operator = (TLog &&) = delete;
    TLog & operator = (const TLog &) = delete;
#endif

    // helper, useful for temporary replacement of message carriers:
    inline void swap(TLog & other)
    { std::swap(this->private_, other.private_); }

    //----------------------------------------------------------------
    // Replace
    //
    // RAII helper for temporary replacement of message carriers:
    //
    struct Replace
    {
      TLog & original_;
      TLog & replacement_;

      Replace(TLog & original, TLog & replacement):
        original_(original),
        replacement_(replacement)
      {
        // replace:
        original_.swap(replacement_);
      }

      ~Replace()
      {
        // restore:
        replacement_.swap(original_);
      }

    private:
      // intentionally disabled:
      Replace(const Replace &);
      Replace & operator = (const Replace &);
    };

    // dispose of all carriers associated with this log instance:
    void clear();

    // add or update the carrier associated with a given carrierId:
    void assign(const std::string & carrierId,
                IMessageCarrier * carrier);

    // dispose of a carrier associated with a given carrierId:
    void remove(const std::string & carrierId);

    //! broadcast a given message to every carrier
    //! registered with this log instance:
    void deliver(int messagePriority,
                 const char * source,
                 const char * message);

    inline void error(const char * source, const char * message)
    { deliver(kError, source, message); }

    inline void warn(const char * source, const char * message)
    { deliver(kWarning, source, message); }

    inline void info(const char * source, const char * message)
    { deliver(kInfo, source, message); }

    inline void debug(const char * source, const char * message)
    { deliver(kDebug, source, message); }

    //----------------------------------------------------------------
    // Scribe
    //
    struct YAE_API Scribe
    {
      //----------------------------------------------------------------
      // Private
      //
      struct YAE_API Private
      {
        Private(TLog & logger, int priority, const char * source);
        ~Private();

        TLog & logger_;
        int priority_;
        const char * source_;
        mutable std::ostringstream oss_;
      };

      Scribe(TLog & logger, int priority, const char * source):
        private_(new Private(logger, priority, source))
      {}

      template <typename TData>
      Scribe
      operator << (const TData & data) const
      {
        private_->oss_ << data;
        return Scribe(*this);
      }

    protected:
      yae::shared_ptr<Private> private_;
    };

    inline Scribe error(const char * source)
    { return Scribe(*this, kError, source); }

    inline Scribe warn(const char * source)
    { return Scribe(*this, kWarning, source); }

    inline Scribe info(const char * source)
    { return Scribe(*this, kInfo, source); }

    inline Scribe debug(const char * source)
    { return Scribe(*this, kDebug, source); }

  private:
    struct Private;
    Private * private_;
  };

  //----------------------------------------------------------------
  // to_str
  //
  YAE_API const char *
  to_str(TLog::TPriority p);

  //----------------------------------------------------------------
  // logger
  //
  YAE_API TLog & logger();

  //----------------------------------------------------------------
  // log
  //
  YAE_API void
  log(int priority, const char * source, const char * format, ...);

  //----------------------------------------------------------------
  // LogGate
  //
  // Throttle for repetitive error reports, keyed by source location:
  // the first occurrence of an error at a given source location is
  // reported in full; further occurrences within the report window
  // are suppressed and counted; once the report window elapses a
  // single summary report is emitted with the number of suppressed
  // occurrences.
  //
  struct YAE_API LogGate
  {
    enum TResult
    {
      kSuppress,       // do not log this occurrence
      kReport,         // log this occurrence in full
      kReportSummary   // log a summary covering the suppressed
                       // occurrences accumulated so far
    };

    LogGate(const char * file, int line, unsigned windowSec = 10);

    TResult result_;
    unsigned suppressed_; // occurrences suppressed since the last report
  };

}


//----------------------------------------------------------------
// yae_error
//
#define yae_error yae::logger().error(__FILE__ ":" YAE_STR(__LINE__))

//----------------------------------------------------------------
// yae_warn
//
#define yae_warn yae::logger().warn(__FILE__ ":" YAE_STR(__LINE__))

//----------------------------------------------------------------
// yae_info
//
#define yae_info yae::logger().info(__FILE__ ":" YAE_STR(__LINE__))

//----------------------------------------------------------------
// yae_debug
//
#define yae_debug yae::logger().debug(__FILE__ ":" YAE_STR(__LINE__))


//----------------------------------------------------------------
// yae_elog
//
#define yae_elog(format, ...)                                           \
  yae::log(yae::TLog::kError,                                           \
           __FILE__ ":" YAE_STR(__LINE__),                              \
           (format),                                                    \
           ##__VA_ARGS__ )

//----------------------------------------------------------------
// yae_wlog
//
#define yae_wlog(format, ...)                                           \
  yae::log(yae::TLog::kWarning,                                         \
           __FILE__ ":" YAE_STR(__LINE__),                              \
           (format),                                                    \
           ##__VA_ARGS__ )

//----------------------------------------------------------------
// yae_ilog
//
#define yae_ilog(format, ...)                                           \
  yae::log(yae::TLog::kInfo,                                            \
           __FILE__ ":" YAE_STR(__LINE__),                              \
           (format),                                                    \
           ##__VA_ARGS__ )

//----------------------------------------------------------------
// yae_dlog
//
#define yae_dlog(format, ...)                                           \
  yae::log(yae::TLog::kDebug,                                           \
           __FILE__ ":" YAE_STR(__LINE__),                              \
           (format),                                                    \
           ##__VA_ARGS__ )


#endif // YAE_LOG_H_
