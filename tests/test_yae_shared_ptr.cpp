// -*- Mode: c++; tab-width: 8; c-basic-offset: 2; indent-tabs-mode: nil -*-
// NOTE: the first line of this file sets up source code indentation rules
// for Emacs; it is also a hint to anyone modifying this file.

// Created   : Sun Mar 15 18:30:37 MDT 2015
// Copyright : Pavel Koshevoy
// License   : MIT -- http://www.opensource.org/licenses/mit-license.php

// aeyae:
#include "yae/api/yae_shared_ptr.h"
#include "yae/utils/yae_type_name.h"

// standard:
#include <iostream>
#include <list>
#include <set>
#include <vector>

YAE_DISABLE_DEPRECATION_WARNINGS

// boost:
#include <boost/test/unit_test.hpp>

YAE_ENABLE_DEPRECATION_WARNINGS


//----------------------------------------------------------------
// aaa
//
struct aaa
{
#if !(__cplusplus < 201103L)
  aaa(std::string&& data):
    data_(std::move(data))
  {
    // std::cerr << data_ << ", aaa(std::string&&)" << std::endl;
  }

  aaa(aaa&& rhs):
    data_(std::move(rhs.data_))
  {
    // std::cerr << data_ << ", aaa(aaa&&)" << std::endl;
  }
#endif

  aaa(const std::string & data = std::string("aaa")):
    data_(data)
  {
    // std::cerr << data_ << ", aaa(const std::string &)" << std::endl;
  }

  aaa(const aaa & rhs):
    data_(rhs.data_)
  {
    // std::cerr << data_ << ", aaa(const aaa &)" << std::endl;
  }

  virtual ~aaa()
  {
    // std::cerr << data_ << ", ~aaa()" << std::endl;
  }

  std::string data_;
};

//----------------------------------------------------------------
// bbb
//
struct bbb : public aaa
{
  bbb(const char * msg = "bbb"):
    aaa(std::string(msg))
  {}

  bbb(const bbb & rhs):
    aaa(rhs)
  {}

  virtual ~bbb()
  {}
};

//----------------------------------------------------------------
// ccc
//
struct ccc : public bbb
{
  ccc(const char * msg = "ccc"):
    bbb(msg)
  {}
};

//----------------------------------------------------------------
// ddd
//
struct ddd : public bbb
{
  ddd(const char * msg = "ddd"):
    bbb(msg)
  {}
};

//----------------------------------------------------------------
// eee
//
struct eee : public aaa
{
  eee(const char * msg = "eee"):
    aaa(msg)
  {}
};

BOOST_AUTO_TEST_CASE(yae_shared_ptr)
{
  typedef yae::shared_ptr<aaa> APtr;
  typedef yae::shared_ptr<bbb, aaa> BPtr;
  typedef yae::shared_ptr<ccc, aaa> CPtr;
  typedef yae::shared_ptr<ddd, aaa> DPtr;
  typedef yae::shared_ptr<eee, aaa> EPtr;

  typedef APtr::weak_ptr_type AWPtr;
  typedef BPtr::weak_ptr_type BWPtr;
  typedef CPtr::weak_ptr_type CWPtr;
  typedef DPtr::weak_ptr_type DWPtr;
  typedef EPtr::weak_ptr_type EWPtr;

  AWPtr wa;
  BWPtr wb;
  CWPtr wc;
  DWPtr wd;
  EWPtr we;

  // test sizeof:
  BOOST_CHECK_EQUAL(sizeof(APtr), sizeof(aaa *));

  // test pointer casts:
  {
    APtr aa(new aaa("aa"));
    BOOST_CHECK(aa.cast<aaa>());
    BOOST_CHECK(!aa.cast<bbb>());
    BOOST_CHECK(!aa.cast<ccc>());
    BOOST_CHECK(!aa.cast<ddd>());
    BOOST_CHECK(!aa.cast<eee>());

    wa = aa;

    APtr ab(new bbb("ab"));
    BOOST_CHECK(ab.cast<aaa>());
    BOOST_CHECK(ab.cast<bbb>());
    BOOST_CHECK(!ab.cast<ccc>());
    BOOST_CHECK(!ab.cast<ddd>());
    BOOST_CHECK(!ab.cast<eee>());

    wb = ab;

    APtr ac(new ccc("ac"));
    BOOST_CHECK(ac.cast<aaa>());
    BOOST_CHECK(ac.cast<bbb>());
    BOOST_CHECK(ac.cast<ccc>());
    BOOST_CHECK(!ac.cast<ddd>());
    BOOST_CHECK(!ac.cast<eee>());

    wc = ac;

    APtr ad(new ddd("ad"));
    BOOST_CHECK(ad.cast<aaa>());
    BOOST_CHECK(ad.cast<bbb>());
    BOOST_CHECK(!ad.cast<ccc>());
    BOOST_CHECK(ad.cast<ddd>());
    BOOST_CHECK(!ad.cast<eee>());

    wd = ad;

    APtr ae(new eee("ae"));
    BOOST_CHECK(ae.cast<aaa>());
    BOOST_CHECK(!ae.cast<bbb>());
    BOOST_CHECK(!ae.cast<ccc>());
    BOOST_CHECK(!ae.cast<ddd>());
    BOOST_CHECK(ae.cast<eee>());

    we = ae;
  }

  APtr a(new aaa("AAA"));
  BPtr b(new bbb("BBB"));
  CPtr c(new ccc("CCC"));
  DPtr d(new ddd("DDD"));

  APtr aa = b;
  BPtr bb = aa;
  BOOST_CHECK_EQUAL(bb.get(), aa.get());

  EPtr ee = APtr(new eee("EEE"));
  BOOST_CHECK_EQUAL(ee->data_, std::string("EEE"));

  DPtr().swap(d);
  BOOST_CHECK(!d);

  d.reset(new ddd("DDD.2"));
  BOOST_CHECK(d);
}


//----------------------------------------------------------------
// Node
//
struct Node
{
  Node(std::size_t id = 0):
    id_(id)
  {}

  yae::weak_ptr<Node> self_;
  yae::weak_ptr<Node> prev_;
  std::size_t id_;
};

BOOST_AUTO_TEST_CASE(yae_weak_ptr)
{
  // verify node self-reference via weak_ptr works as expected:
  std::vector<yae::shared_ptr<Node> > nodes;
  for (std::size_t i = 0; i < 1000000; i++)
  {
    yae::shared_ptr<Node> node(new Node(i));
    node->self_ = node;
    if (!nodes.empty())
    {
      node->prev_ = nodes.back();
    }

    nodes.push_back(node);
  }

  std::list<yae::shared_ptr<Node> > node_list(nodes.begin(), nodes.end());
  std::set<yae::shared_ptr<Node> > node_set(nodes.begin(), nodes.end());
  nodes.clear();
  node_list.clear();
  node_set.clear();
  BOOST_CHECK(true);
}


namespace hypothetical
{
  struct Interface
  {
    virtual ~Interface() {}
    virtual Interface * clone() const = 0;
    virtual const char * name() const = 0;
  };

  struct Copier
  {
    template <typename TData>
    inline static
    TData * copy(const TData * src)
    {
      return src ? src->clone() : NULL;
    }
  };

  struct Hello : Interface
  {
    Hello(const char * name = ""):
      name_(name)
    {}

    virtual Hello * clone() const
    { return new Hello(*this); }

    virtual const char * name() const
    { return name_.c_str(); }

    inline bool operator == (const Hello & other) const
    { return name_ == other.name_; }

    inline bool operator < (const Hello & other) const
    { return name_ < other.name_; }

    std::string name_;
  };

  struct World : Interface
  {
    virtual World * clone() const
    { return new World(*this); }

    virtual const char * name() const
    { return "World"; }
  };

  inline std::ostream & operator << (std::ostream & os, const Interface & b)
  {
    return (os << b.name());
  }
}

BOOST_AUTO_TEST_CASE(yae_optional)
{
  typedef yae::optional<hypothetical::Interface,
                        hypothetical::Interface,
                        hypothetical::Copier> TBase;

  typedef yae::optional<hypothetical::Hello,
                        hypothetical::Interface,
                        hypothetical::Copier> THello;

  typedef yae::optional<hypothetical::World,
                        hypothetical::Interface,
                        hypothetical::Copier> TWorld;

  TBase b;
  b.reset(hypothetical::Hello("hello"));

  THello hb = b;
  THello hh = hb;
  BOOST_CHECK_EQUAL(hb, hh);

  TWorld w;
  w.reset(hypothetical::World());
  BOOST_CHECK_NE(b.get(), w.get());

  THello h2(hypothetical::Hello("hello"));
  BOOST_CHECK_EQUAL(hh, h2);

  TWorld w2 = h2;
  BOOST_CHECK(!w2);

  TBase b2(hypothetical::Hello("b2"));
  THello h3(b2);
  BOOST_CHECK_EQUAL(h3, THello(b2));
}


//----------------------------------------------------------------
// Item: weak_ptr lock()/teardown accounting
//
static unsigned items_created = 0;
static unsigned items_destroyed = 0;

struct Item
{
  Item(): v_(0) { items_created++; }

  int touch() { return ++v_; }

  ~Item() { items_destroyed++; }

  int v_;
};

BOOST_AUTO_TEST_CASE(yae_weak_ptr_lock)
{
  // lock() pins an object that is still owned and never resurrects a
  // destroyed one; the object's destructor must run exactly once:
  typedef yae::shared_ptr<Item> ItemPtr;
  typedef yae::weak_ptr<Item> ItemWeak;

  const unsigned created0 = items_created;
  const unsigned destroyed0 = items_destroyed;

  ItemWeak w;
  {
    ItemPtr s(new Item);
    w = s;

    ItemPtr p = w.lock();
    BOOST_CHECK(p);
    BOOST_CHECK_EQUAL(s.use_count(), 2);
    BOOST_CHECK(!w.expired());

    p.reset();

    // s is still the owner, so w must not report expired:
    BOOST_CHECK(!w.expired());
    BOOST_CHECK_EQUAL(s.use_count(), 1);
  }

  // s is gone: w can no longer lock():
  BOOST_CHECK(w.expired());
  BOOST_CHECK_EQUAL(w.use_count(), 0);

  ItemWeak w2(w);
  ItemPtr p2 = w2.lock();
  BOOST_CHECK(!p2);

  BOOST_CHECK_EQUAL(items_created - created0, 1);
  BOOST_CHECK_EQUAL(items_destroyed - destroyed0, 1);
}

BOOST_AUTO_TEST_CASE(yae_weak_ptr_null_value)
{
  // a null-valued shared_ptr is a live owner of a null-valued block,
  // but a weak_ptr made from it keeps its own null-valued block and is
  // born expired, matching boost::weak_ptr semantics:
  typedef yae::shared_ptr<Item> ItemPtr;
  typedef yae::weak_ptr<Item> ItemWeak;

  ItemPtr null_obj;
  BOOST_CHECK(!null_obj);
  BOOST_CHECK_EQUAL(null_obj.use_count(), 1);

  ItemWeak w(null_obj);
  BOOST_CHECK_EQUAL(w.use_count(), 0);
  BOOST_CHECK(w.expired());

  ItemPtr locked = w.lock();
  BOOST_CHECK(!locked);
  BOOST_CHECK_EQUAL(locked.use_count(), 1);

  // an ordinary expired weak_ptr after the last owner is gone:
  {
    ItemPtr p(new Item);
    ItemWeak w2(p);
    p.reset();
    BOOST_CHECK_EQUAL(w2.use_count(), 0);
    BOOST_CHECK(w2.expired());
    BOOST_CHECK(!w2.lock());
  }
}

BOOST_AUTO_TEST_CASE(yae_weak_ptr_cast)
{
  // dynamic casts through shared_ptr::cast() and weak_ptr::cast():
  // the success paths re-use an existing control block and delete the
  // temporary's own placeholder block directly, so the placeholder
  // must never end up aliased or double-counted:
  typedef yae::shared_ptr<bbb> BPtr;
  typedef yae::weak_ptr<bbb> BWPtr;

  BPtr b(new ccc("cc"));
  BWPtr wb(b);

  // shared_ptr::cast() success shares the very same control block:
  yae::shared_ptr<ccc, bbb> bc = b.cast<ccc>();
  BOOST_CHECK(bc);
  BOOST_CHECK(bc.get() == static_cast<ccc *>(b.get()));
  BOOST_CHECK_EQUAL(b.use_count(), 2);

  // weak_ptr::cast() success shares it too:
  yae::weak_ptr<ccc, bbb> wc = wb.cast<ccc>();
  BOOST_CHECK(!wc.expired());

  yae::shared_ptr<ccc, bbb> c = wc.lock();
  BOOST_CHECK(c);
  BOOST_CHECK_EQUAL(b.use_count(), 3);

  c.reset();
  BOOST_CHECK_EQUAL(b.use_count(), 2);

  // weak_ptr::cast() failure leaves an expired weak_ptr behind:
  yae::weak_ptr<ddd, bbb> wd = wb.cast<ddd>();
  BOOST_CHECK(wd.expired());

  yae::shared_ptr<ddd, bbb> d = wd.lock();
  BOOST_CHECK(!d);

  BOOST_CHECK_EQUAL(b.use_count(), 2);
}


#if !(__cplusplus < 201103L)

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

//----------------------------------------------------------------
// Slow: a deliberately slow destructor widens the teardown window for
// the regression tests below: lock() racing the last strong reference,
// and the shared/weak release race against control block destruction.
//
static std::atomic<unsigned> slows_created(0);
static std::atomic<unsigned> slows_destroyed(0);

struct Slow
{
  Slow(): v_(0) { slows_created++; }

  // atomic, because several lock() owners may touch the same object
  // concurrently in the tests below; this is not what we are testing:
  int touch() { return ++v_; }

  ~Slow()
  {
    slows_destroyed++;
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }

  std::atomic<int> v_;
};

BOOST_AUTO_TEST_CASE(yae_weak_ptr_lock_vs_reset)
{
  // a tight lock()/dereference loop racing the last strong reference
  // being dropped on another thread - a capture thread closing a
  // session while a scan thread looks it up:
  typedef yae::shared_ptr<Slow> SlowPtr;
  typedef yae::weak_ptr<Slow> SlowWeak;

  const unsigned created0 = slows_created.load();

  std::atomic<bool> stop(false);
  std::atomic<unsigned> locked(0), derefed(0);

  SlowPtr owner(new Slow);
  SlowWeak w(owner);

  std::thread killer(
    [&]
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(150));
      owner.reset();
      stop.store(true);
    });

  while (!stop.load())
  {
    SlowPtr p = w.lock();
    if (p)
    {
      locked++;
      p->touch();
      derefed++;
    }
  }

  killer.join();

  BOOST_CHECK(locked.load() > 0);
  BOOST_CHECK_EQUAL(locked.load(), derefed.load());

  // one object, destroyed exactly once:
  BOOST_CHECK_EQUAL(slows_created.load() - created0, 1);
  BOOST_CHECK_EQUAL(slows_destroyed.load(), slows_created.load());
}

BOOST_AUTO_TEST_CASE(yae_weak_ptr_teardown_race)
{
  // the last strong reference goes away while weak copies are made and
  // locked on other threads: the data object and its control block must
  // each be destroyed exactly once - the strong release and the last
  // weak release may happen at the same instant, in either order:
  enum { Rounds = 100, Readers = 4 };

  typedef yae::shared_ptr<Slow> SlowPtr;
  typedef yae::weak_ptr<Slow> SlowWeak;

  const unsigned created0 = slows_created.load();

  std::mutex published_mutex;
  SlowWeak published;
  std::atomic<bool> stop(false);
  std::atomic<unsigned> ok(0), fail(0);

  std::thread killer(
    [&]
    {
      for (int k = 0; k < Rounds; ++k)
      {
        SlowPtr q(new Slow);
        {
          std::lock_guard<std::mutex> lock(published_mutex);
          published = q;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        q.reset();                  // last strong ref, outside the mutex
      }
      stop.store(true);
    });

  std::vector<std::thread> readers;
  for (int t = 0; t < Readers; t++)
  {
    readers.push_back(
      std::thread(
        [&]
        {
          while (!stop.load())
          {
            SlowWeak mine;
            {
              std::lock_guard<std::mutex> lock(published_mutex);
              mine = published;
            }
            SlowPtr p = mine.lock();
            if (p)
            {
              p->touch();
              ok++;
            }
            else
            {
              fail++;
            }
          }
        }));
  }

  for (std::thread & reader : readers)
  {
    reader.join();
  }
  killer.join();

  BOOST_CHECK_EQUAL(slows_created.load() - created0, unsigned(Rounds));

  // every Slow destroyed exactly once - the plain-build counterpart of
  // what ASan reports when destroy_data_ptr() runs twice:
  BOOST_CHECK_EQUAL(slows_destroyed.load(), slows_created.load());
}

#endif // C++11
