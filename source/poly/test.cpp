#include "poly/cbor.hpp"
#include "poly/core/help.hpp"
#include "poly/ini.hpp"
#include "poly/json.hpp"
#include "poly/pack.hpp"
#include "poly/toml.hpp"
#include "poly/tool/bom.hpp"
#include "poly/tool/same.hpp"
#include "poly/xml.hpp"
#include "poly/yaml.hpp"

#include <list>
#include <deque>
#include <print>
#include <cassert>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <forward_list>

namespace poly_version
{
   constexpr auto throws = []( auto&& function)
   {
      try { function(); return false; }
      catch( ... ) { return true; }
   };

   static_assert( std::is_trivially_copyable_v< poly::node::nothing>);
   static_assert( std::is_trivially_copyable_v< poly::node::boolean>);
   static_assert( std::is_trivially_copyable_v< poly::node::integer>);
   static_assert( std::is_trivially_copyable_v< poly::node::decimal>);
   static_assert( std::is_trivially_copyable_v< poly::node::local_date>);
   static_assert( std::is_trivially_copyable_v< poly::node::local_time>);
   static_assert( std::is_trivially_copyable_v< poly::node::local_datetime>);
   static_assert( std::is_trivially_copyable_v< poly::node::zoned_datetime>);

   namespace core::help::test
   {
      namespace cases
      {
         void space()
         {
            // all std::isspace characters
            assert( core::help::is::space( ' '));
            assert( core::help::is::space( '\t'));
            assert( core::help::is::space( '\n'));
            assert( core::help::is::space( '\v'));
            assert( core::help::is::space( '\f'));
            assert( core::help::is::space( '\r'));

            // non-space characters
            assert( ! core::help::is::space( 'a'));
            assert( ! core::help::is::space( '0'));
            assert( ! core::help::is::space( '\0'));
            assert( ! core::help::is::space( '!'));
         }

         void white()
         {
            // whitespace in JSON, TOML, YAML and XML
            assert( core::help::is::white( ' '));
            assert( core::help::is::white( '\t'));
            assert( core::help::is::white( '\n'));
            assert( core::help::is::white( '\r'));

            // std::isspace characters that are not
            assert( ! core::help::is::white( '\v'));
            assert( ! core::help::is::white( '\f'));

            // non-space characters
            assert( ! core::help::is::white( 'a'));
            assert( ! core::help::is::white( '\0'));
         }

         void classify()
         {
            assert( core::help::is::digit( '0'));
            assert( core::help::is::digit( '9'));
            assert( ! core::help::is::digit( 'a'));

            assert( core::help::is::lower( 'a'));
            assert( core::help::is::lower( 'z'));
            assert( ! core::help::is::lower( 'A'));

            assert( core::help::is::upper( 'A'));
            assert( core::help::is::upper( 'Z'));
            assert( ! core::help::is::upper( 'a'));

            assert( core::help::is::alpha( 'a'));
            assert( core::help::is::alpha( 'Z'));
            assert( ! core::help::is::alpha( '0'));

            assert( core::help::is::alnum( 'a'));
            assert( core::help::is::alnum( '9'));
            assert( ! core::help::is::alnum( '_'));

            assert( core::help::is::xdigit( '0'));
            assert( core::help::is::xdigit( 'f'));
            assert( core::help::is::xdigit( 'F'));
            assert( ! core::help::is::xdigit( 'g'));

            assert( core::help::is::cntrl( '\0'));
            assert( core::help::is::cntrl( '\n'));
            assert( core::help::is::cntrl( 0x7F));
            assert( ! core::help::is::cntrl( ' '));
            assert( ! core::help::is::cntrl( 'a'));
         }
      } // cases

      void all()
      {
         cases::space();
         cases::white();
         cases::classify();
      }
   } // core::help::test

   namespace base::test
   {
      namespace cases
      {
         void access()
         {
            node source;

            source[ "aaa"] = nullptr;
            source[ "bbb"] = true;
            source[ "ccc"] = -42;
            source[ "ddd"] = 3.14;
            source[ "eee"] = "qwerty";
            source[ "fff"][ 0] = 123456;
            source[ "ggg"][ "xxx"] = 123;
            source[ "ggg"][ "yyy"] = 456;
            source[ "ggg"][ "zzz"] = 789;

            assert( source[ "aaa"].as_nothing() == nullptr);
            assert( source[ "bbb"].as_boolean() == true);
            assert( source[ "ccc"].as_integer() == -42);
            assert( source[ "ddd"].as_decimal() == 3.14);
            assert( source[ "eee"].as_string() == "qwerty");
            assert( ! source[ "fff"].as_array().empty());
            assert( ! source[ "ggg"].as_object().empty());

            assert( source[ "ggg"][ "xxx"].is_numeric());
            assert( source[ "ggg"][ "yyy"].is_numeric());
            assert( source[ "ggg"][ "zzz"].is_numeric());

            assert( source[ "aaa"].is_null());
            assert( source[ "bbb"].is_true());
            assert( ! source[ "bbb"].is_false());
            assert( source[ "ccc"].is_numeric());
            assert( source[ "ddd"].is_numeric());
            assert( source[ "eee"].is_scalar());

            assert( source.at( "ggg").at( "yyy").as_integer() == 456);
            assert( source.at( "fff").at( 0).as_integer() == 123456);

            assert( source( "fff")( 0)->to_integer() != nullptr);
            assert( source( "ggg")( "yyy")->to_integer() != nullptr);
         }
         void binary()
         {
            // basic decode
            const node::binary hello{ std::byte{0x48}, std::byte{0x65}, std::byte{0x6C}, std::byte{0x6C}, std::byte{0x6F}};
            const node::binary man{ std::byte{0x4D}, std::byte{0x61}, std::byte{0x6E}};

            assert( core::help::transform::binary( "SGVsbG8=") == hello);
            assert( core::help::transform::binary( "TWFu") == man);
            assert( core::help::transform::binary( "") == node::binary{});

            // whitespace tolerance
            assert( core::help::transform::binary( "SGVs\nbG8=") == hello);
            assert( core::help::transform::binary( "SGVs bG8=") == hello);

            // invalid character
            assert( ! core::help::transform::binary( "SGVs!G8="));
         }
      } // cases

      void all()
      {
         cases::access();
         cases::binary();
      }
   } // base::test

   namespace tool::test
   {
      namespace cases
      {
         void bom()
         {
            assert( json::parse( tool::bom::skip( "\xEF\xBB\xBF{}")).is_object());
            assert( json::parse( tool::bom::skip( "{}")).is_object());
         }

         void same()
         {
            assert( tool::same::test( json::parse( R"({"a":{"b":[1,{"c":2}]},"d":3})")));
            assert( ! tool::same::test( json::parse( R"({"a":1,"a":2})")));
            assert( ! tool::same::test( json::parse( R"({"a":{"b":1,"b":2}})")));
            assert( ! tool::same::test( json::parse( R"([{"a":1,"a":2}])")));

            auto data = json::parse( R"({"a":1,"b":[{"x":1,"x":2}],"a":{"y":1,"y":2},"c":{"z":1}})");
            const auto copy = tool::same::cull( node{ data});
            tool::same::cull( data);
            assert( json::compact::write( data) == R"({"a":1,"b":[{"x":1}],"c":{"z":1}})");
            assert( json::compact::write( copy) == json::compact::write( data));
         }
      } // cases

      void all()
      {
         cases::bom();
         cases::same();
      }
   } // tool::test

   namespace json::test
   {
      namespace cases
      {
         namespace detail
         {
            auto roundtrip( const node& node)
            {
               const auto source = write( node);
               const auto target = write( parse( source));
               assert( source == target);
            }
         } // detail

         void roundtrip()
         {
            detail::roundtrip( nullptr);
            detail::roundtrip( true);
            detail::roundtrip( false);
            detail::roundtrip( 42);
            detail::roundtrip( 3.14);
            detail::roundtrip( " \\ hello \n\u0007\t world \\ ");

            node source;
            source[ "aaa"] = nullptr;
            source[ "bbb"] = true;
            source[ "ccc"] = -42;
            source[ "ddd"] = 3.14;
            source[ "eee"] = "qwerty";
            source[ "fff"][ 0] = 123456;
            source[ "ggg"][ "xxx"] = 123;
            source[ "ggg"][ "yyy"] = 456;
            source[ "ggg"][ "zzz"] = 789;
            detail::roundtrip( source);
         }

         void direct()
         {
            assert( json::parse( "null").as_nothing() == nullptr);
            assert( json::parse( "true").as_boolean() == true);
            assert( json::parse( "false").as_boolean() == false);
            assert( json::parse( "-42").as_integer() == -42);
            assert( json::parse( "3.14").as_decimal() == 3.14);
         }

         void string()
         {
            assert( json::parse( R"("\b")").as_string() == "\b");
            assert( json::parse( R"("\\")").as_string() == "\\");
            assert( json::parse( R"("\n")").as_string() == "\n");


            assert( json::parse( R"("\u0041")").as_string() == "\x41");
            assert( json::parse( R"("\u00A3")").as_string() == "\xC2\xA3");
            assert( json::parse( R"("\u20AC")").as_string() == "\xE2\x82\xAC");
            assert( json::parse( R"("\uD83D\uDE00")").as_string() == "\xF0\x9F\x98\x80");

            assert( json::parse( R"("\f")").as_string() == "\f");
            assert( json::parse( R"("\r")").as_string() == "\r");
            assert( json::parse( R"("\t")").as_string() == "\t");
            assert( json::parse( R"("\/")").as_string() == "/");
         }

         void strict_gentle()
         {
            node source;
            source[ "t"] = core::help::transform::instant( "2025-01-01").value();

            // strict: check throws on instant
            try { json::check( source); assert( false); }
            catch( const std::invalid_argument&) {}

            // gentle: writes instant as quoted string
            const auto text = json::elegant::write( source);
            auto parsed = json::parse( text);
            assert( parsed.at( "t").is_string());

            // duplicate keys are allowed
            assert( json::check( json::parse( R"({"a":1,"a":2})")).as_object().count( "a") == 2);
         }

         void binary()
         {
            const node::binary hello{ std::byte{0x48}, std::byte{0x65}, std::byte{0x6C}, std::byte{0x6C}, std::byte{0x6F}};

            // strict: check throws on binary
            { node source; source[ "b"] = hello;
              assert( throws( [&]{ json::check( source); })); }

            // gentle write contains base64
            { node source; source[ "b"] = hello;
              const auto text = json::elegant::write( source);
              assert( text.contains( "SGVsbG8="));

              // round-trip via manual decode
              auto parsed = json::parse( text);
              const auto decoded = core::help::transform::binary( parsed.at( "b").as_string());
              assert( decoded && *decoded == hello); }
         }

         void containers()
         {
            node source;
            source[ "aaa"] = nullptr;
            source[ "bbb"] = true;
            source[ "ccc"] = -42;
            source[ "ddd"] = 3.14;
            source[ "eee"] = "qwerty";

            const auto text = write( source);

            // std::vector< char> as source
            const std::vector< char> chars{ text.begin(), text.end()};
            assert( write( parse( chars)) == text);

            std::vector< std::byte> bytes;
            for( const auto sign : text) bytes.push_back( static_cast< std::byte>( sign));
            assert( write( parse( bytes)) == text);

            // round-trip: string -> parse -> vector<byte> target -> parse -> string
            std::vector< std::byte> binary;
            write( parse( text), binary);
            assert( write( parse( binary)) == text);

            // non contiguous containers as source
            const std::deque< char> deque{ text.begin(), text.end()};
            assert( write( parse( deque)) == text);

            const std::list< char> list{ text.begin(), text.end()};
            assert( write( parse( list)) == text);

            const std::forward_list< char> forward{ text.begin(), text.end()};
            assert( write( parse( forward)) == text);

            const std::deque< std::byte> blobs{ bytes.begin(), bytes.end()};
            assert( write( parse( blobs)) == text);
         }

         void sources()
         {
            // larger than the internal buffer, so that strings and numbers cross its edges
            node source = node::array{};
            for( std::size_t index = 0; index < 1000; ++index)
            {
               source[ index][ "text"] = std::string( index % 50, 'x') + "\"\\\n\u00e5";
               source[ index][ "decimal"] = static_cast< node::decimal>( index) * 3.25;
               source[ index][ "integer"] = -static_cast< node::integer>( index) * 1234567;
            }

            const auto text = write( source);
            assert( text.size() > core::load::pipe::gage);

            std::istringstream stream{ text};
            assert( write( parse( stream)) == text);

            const std::deque< char> deque{ text.begin(), text.end()};
            assert( write( parse( deque)) == text);

            const std::list< char> list{ text.begin(), text.end()};
            assert( write( parse( list)) == text);

            const std::forward_list< char> forward{ text.begin(), text.end()};
            assert( write( parse( forward)) == text);
         }

         void whitespace()
         {
            // vertical tab and form feed are not whitespace
            assert( throws( []{ parse( "[1,\v2]"); }));
            assert( throws( []{ parse( "[1,\f2]"); }));
         }

      } // cases

      void all()
      {
         cases::roundtrip();
         cases::direct();
         cases::string();
         cases::strict_gentle();
         cases::binary();
         cases::containers();
         cases::sources();
         cases::whitespace();
      }
   } // json::test

   namespace toml::test
   {
      namespace cases
      {
         namespace detail
         {
            //! the tree read back from what was written is the same tree, in both modes
            void same( const std::string_view json)
            {
               const auto source = json::parse( json);
               assert( json::compact::write( toml::parse( toml::elegant::write( source))) == json::compact::write( source));
               assert( json::compact::write( toml::parse( toml::compact::write( source))) == json::compact::write( source));
            }
         } // detail

         void parse()
         {
            const std::string_view source = R"(
# this is a TOML document
key = "value"
bare."quoted" = 'bare with quoted'
bare-key = 'bare key 1'
bare_key = 'bare key 2'
"quoted key".bare = "quoted with bare"
"" = "blank"
[a.b.c] # just a comment 
# just another comment
boolean = true
integer = 42
decimal = 3.14
42s = [ -42, +0x2A, -0o52, +0b101010]
not_a_number = NaN
infinite = Inf
'big integer' = 123_456_789
"multiline basic" = """
this is a
   " multi line"" \

   basic 
   """""""
multiline_literal = '''
   multi ' line
   literal
'''
[[ numbers ]]
small.decimal = -3.14
small.integer = -42
[[ numbers ]]
small.decimal = 3.14
small.integer = 42
[inline]
table = { a = 1, b = 2, c = 3, d.f.g = true }
[unicode]
arrow = "\u2192"
smile = "\uD83D\uDE00"
earth = "\U0001F30D"

)";

            const poly::node table = toml::parse( source);

            assert( table.at( "key").as_string() == "value");
            assert( table.at( "bare").at( "quoted").as_string() == "bare with quoted");
            assert( table.at( "bare-key").as_string() == "bare key 1");
            assert( table.at( "bare_key").as_string() == "bare key 2");
            assert( table.at( "quoted key").at( "bare").as_string() == "quoted with bare");
            assert( table.at( "").as_string() == "blank");
            const auto c = table( "a")( "b")( "c");
            assert( c( "boolean")->as_boolean() == true);
            assert( c( "integer")->as_integer() == 42);
            assert( c( "decimal")->as_decimal() == 3.14);
            assert( c( "42s")->as_array().back().as_integer() == 42);
            assert( std::isnan( c( "not_a_number")->as_decimal()));
            assert( std::isinf( c( "infinite")->as_decimal()));
            assert( c( "multiline basic")->as_string() == "this is a\n   \" multi line\"\" basic \n   \"\"\"\"");
            assert( c( "multiline_literal")->as_string() == "   multi ' line\n   literal\n");
            assert( table( "numbers")( 0)( "small")( "decimal")->as_decimal() == -3.14);
            assert( table( "numbers")( 0)( "small")( "integer")->as_integer() == -42);
            assert( table( "numbers")( 1)( "small")( "decimal")->as_decimal() == 3.14);
            assert( table( "numbers")( 1)( "small")( "integer")->as_integer() == 42);
            assert( table( "inline")( "table")( "d")( "f")( "g")->as_boolean() == true);
            assert( table( "unicode")( "arrow")->as_string().size() == 3);
            assert( table( "unicode")( "smile")->as_string().size() == 4);
            assert( table( "unicode")( "earth")->as_string().size() == 4);
         }

         void elegant()
         {
            // underscore grouping for large integers
            {
               node source;
               source[ "n"] = 1234567890L;
               assert( toml::write( source) == "n = 1_234_567_890\n");
            }

            // single-quote strings when no single-quote or control chars
            {
               node source;
               source[ "a"] = "hello world";
               source[ "b"] = "say \"hi\"";
               source[ "c"] = "line\none";
               const auto text = toml::write( source);
               assert( text.contains( "a = 'hello world'"));
               assert( text.contains( "b = 'say \"hi\"'"));
               assert( text.contains( "c = \"line\\none\""));
            }

            // inline tables for shallow array of objects — compact only
            {
               node source;
               source[ "points"][ 0][ "x"] = 1L;
               source[ "points"][ 0][ "y"] = 2L;
               source[ "points"][ 1][ "x"] = 3L;
               source[ "points"][ 1][ "y"] = 4L;

               const auto compact = toml::compact::write( source);
               assert( compact.contains( "points = [{ x = 1, y = 2 }, { x = 3, y = 4 }]"));

               const auto elegant = toml::write( source);
               assert( ! elegant.contains( "[{"));
               assert( elegant.contains( "[[points]]"));

               const auto target = toml::parse( compact);
               assert( target.at( "points").as_array().size() == 2);
               assert( target.at( "points").at( 0).at( "x").as_integer() == 1);
               assert( target.at( "points").at( 1).at( "y").as_integer() == 4);
            }

            // compact writer does NOT produce single quotes
            {
               node source;
               source[ "s"] = "hello";
               source[ "points"][ 0][ "x"] = 1L;
               source[ "points"][ 1][ "x"] = 2L;

               const auto text = toml::compact::write( source);
               assert( ! text.contains( '\''));
            }
         }

         void write()
         {
            // flat table roundtrip
            {
               node source;
               source[ "a"] = true;
               source[ "b"] = -42;
               source[ "c"] = 3.14;
               source[ "d"] = "hello";

               const auto target = toml::parse( toml::write( source));
               assert( target.at( "a").as_boolean() == true);
               assert( target.at( "b").as_integer() == -42);
               assert( target.at( "c").as_decimal() == 3.14);
               assert( target.at( "d").as_string() == "hello");
            }

            // nested table roundtrip
            {
               node source;
               source[ "outer"][ "inner"] = 42;
               source[ "outer"][ "flag"] = false;

               const auto target = toml::parse( toml::write( source));
               assert( target.at( "outer").at( "inner").as_integer() == 42);
               assert( target.at( "outer").at( "flag").as_boolean() == false);
            }

            // array of tables roundtrip
            {
               node source;
               source[ "items"][ 0][ "x"] = 1;
               source[ "items"][ 1][ "x"] = 2;

               const auto target = toml::parse( toml::write( source));
               assert( target.at( "items").as_array().size() == 2);
               assert( target.at( "items").at( 0).at( "x").as_integer() == 1);
               assert( target.at( "items").at( 1).at( "x").as_integer() == 2);
            }

            // quoted key roundtrip
            {
               node source;
               source[ "my key"] = 99;

               const auto target = toml::parse( toml::write( source));
               assert( target.at( "my key").as_integer() == 99);
            }
         }

         void timestamp()
         {
            using namespace std::chrono_literals;

            // local date
            {
               const auto table = toml::parse( "d = 2024-03-15\n");
               assert( table.at( "d").is_local_date());
               assert( table.at( "d").as_local_date() == std::chrono::local_days{ std::chrono::year{2024}/std::chrono::March/15});
            }

            // local datetime
            {
               const auto table = toml::parse( "dt = 2024-03-15T12:30:00\n");
               assert( table.at( "dt").is_local_datetime());
            }

            // world datetime (with offset)
            {
               const auto table = toml::parse( "dt = 2024-03-15T12:30:00+02:00\n");
               assert( table.at( "dt").is_zoned_datetime());
            }

            // local time
            {
               const auto table = toml::parse( "t = 12:30:00\n");
               assert( table.at( "t").is_local_time());
            }

            // roundtrip local date
            {
               const auto source = toml::parse( "d = 2024-03-15\n");
               const auto target = toml::parse( toml::write( source));
               assert( target.at( "d").is_local_date());
               assert( source.at( "d").as_local_date() == target.at( "d").as_local_date());
            }

            // roundtrip world datetime
            {
               const auto source = toml::parse( "dt = 2024-03-15T12:30:00+00:00\n");
               const auto target = toml::parse( toml::write( source));
               assert( target.at( "dt").is_zoned_datetime());
               assert( source.at( "dt").as_zoned_datetime() == target.at( "dt").as_zoned_datetime());
            }

            // local time with fractional seconds
            {
               const auto table = toml::parse( "t = 12:30:00.123456789\n");
               assert( table.at( "t").is_local_time());
            }

            // local datetime with fractional seconds
            {
               const auto table = toml::parse( "dt = 2024-03-15T12:30:00.123456789\n");
               assert( table.at( "dt").is_local_datetime());
            }

            // zoned datetime with fractional seconds
            {
               const auto table = toml::parse( "dt = 2024-03-15T12:30:00.123456789+00:00\n");
               assert( table.at( "dt").is_zoned_datetime());
            }

            // roundtrip local time with millisecond granularity
            {
               node source;
               source[ "t"] = node::local_time( std::chrono::milliseconds( 45296123));
               const auto target = toml::parse( toml::write( source));
               assert( target.at( "t").is_local_time());
               assert( source.at( "t").as_local_time().to_duration() == target.at( "t").as_local_time().to_duration());
            }

            // roundtrip local datetime with millisecond granularity
            {
               using namespace std::chrono_literals;
               node source;
               source[ "dt"] = node::local_datetime{ std::chrono::local_days{ 2024y/std::chrono::March/15} + 12h + 30min + std::chrono::milliseconds( 123)};
               const auto target = toml::parse( toml::write( source));
               assert( target.at( "dt").is_local_datetime());
               assert( source.at( "dt").as_local_datetime() == target.at( "dt").as_local_datetime());
            }

            // roundtrip world datetime with millisecond granularity
            {
               using namespace std::chrono_literals;
               node source;
               source[ "dt"] = node::zoned_datetime{ std::chrono::sys_days{ 2024y/std::chrono::March/15} + 12h + 30min + std::chrono::milliseconds( 123)};
               const auto target = toml::parse( toml::write( source));
               assert( target.at( "dt").is_zoned_datetime());
               assert( source.at( "dt").as_zoned_datetime() == target.at( "dt").as_zoned_datetime());
            }

            // roundtrip world datetime from system_clock::now()
            {
               node source;
               source[ "now"] = node::instant( std::chrono::system_clock::now());
               const auto target = toml::parse( toml::write( source));
               assert( target.at( "now").is_zoned_datetime());
               assert( source.at( "now").as_zoned_datetime() == target.at( "now").as_zoned_datetime());
            }
         }

         void strict_gentle()
         {
            node source;
            source[ "n"] = nullptr;

            // strict: check throws on nothing
            try { toml::check( source); assert( false); }
            catch( const std::invalid_argument&) {}

            // gentle: writes nothing as "null" string
            const auto text = toml::write( source);
            auto parsed = toml::parse( text);
            assert( parsed.at( "n").is_string());

            // strict: check throws on a root that isn't a table, while write wraps it under an empty key
            const node array = node::array{ 1, 2};
            assert( throws( [&]{ toml::check( array); }));
            assert( toml::parse( toml::write( array)).as_object().at( "").as_array().size() == 2);

            // strict: check throws on duplicate keys
            node twice = node::object{};
            twice.as_object().emplace( "a", 1);
            twice.as_object().emplace( "a", 2);
            assert( throws( [&]{ toml::check( twice); }));
         }

         void binary()
         {
            const node::binary hello{ std::byte{0x48}, std::byte{0x65}, std::byte{0x6C}, std::byte{0x6C}, std::byte{0x6F}};

            // strict: check throws on binary
            { node source; source[ "b"] = hello;
              assert( throws( [&]{ toml::check( source); })); }

            // gentle elegant write contains base64
            { node source; source[ "b"] = hello;
              const auto text = toml::elegant::write( source);
              assert( text.contains( "SGVsbG8="));

              // round-trip via manual decode
              auto parsed = toml::parse( text);
              const auto decoded = core::help::transform::binary( parsed.at( "b").as_string());
              assert( decoded && *decoded == hello); }

            // gentle compact write contains base64
            { node source; source[ "b"] = hello;
              const auto text = toml::compact::write( source);
              assert( text.contains( "SGVsbG8="));

              auto parsed = toml::parse( text);
              const auto decoded = core::help::transform::binary( parsed.at( "b").as_string());
              assert( decoded && *decoded == hello); }
         }

         void empty_inline_table()
         {
            // empty inline table
            {
               const auto table = toml::parse( "a = {}\n");
               assert( table.at( "a").is_object());
               assert( table.at( "a").as_object().empty());
            }

            // empty inline table with whitespace
            {
               const auto table = toml::parse( "a = {   }\n");
               assert( table.at( "a").is_object());
               assert( table.at( "a").as_object().empty());
            }

            // empty inline table nested in an inline table
            {
               const auto table = toml::parse( "a = { b = {} }\n");
               assert( table.at( "a").at( "b").is_object());
               assert( table.at( "a").at( "b").as_object().empty());
            }

            // empty inline table in an array
            {
               const auto table = toml::parse( "a = [ {}, { x = 1 } ]\n");
               assert( table.at( "a").as_array().size() == 2);
               assert( table.at( "a").at( 0).as_object().empty());
               assert( table.at( "a").at( 1).at( "x").as_integer() == 1);
            }
         }

         void duplicate_key()
         {
            // repeated keys are invalid
            assert( throws( []{ toml::parse( "a = 1\na = 2\n"); }));
            assert( throws( []{ toml::parse( "x.y = 1\nx.y = 2\n"); }));
            assert( throws( []{ toml::parse( "[t]\nk = 1\nk = 2\n"); }));
            assert( throws( []{ toml::parse( "a = { b = 1, b = 2 }\n"); }));

            // similar but valid
            {
               const auto table = toml::parse( "x.y = 1\nx.z = 2\n");
               assert( table.at( "x").at( "y").as_integer() == 1);
               assert( table.at( "x").at( "z").as_integer() == 2);
            }

            {
               const auto table = toml::parse( "[t]\nk = 1\n[u]\nk = 2\n");
               assert( table.at( "t").at( "k").as_integer() == 1);
               assert( table.at( "u").at( "k").as_integer() == 2);
            }

            {
               const auto table = toml::parse( "[[t]]\nk = 1\n[[t]]\nk = 2\n");
               assert( table.at( "t").at( 0).at( "k").as_integer() == 1);
               assert( table.at( "t").at( 1).at( "k").as_integer() == 2);
            }

            {
               const auto table = toml::parse( "a = { b.c = 1, b.d = 2 }\n");
               assert( table.at( "a").at( "b").at( "c").as_integer() == 1);
               assert( table.at( "a").at( "b").at( "d").as_integer() == 2);
            }
         }

         void whitespace()
         {
            // vertical tab and form feed are not whitespace
            assert( throws( []{ toml::parse( "a =\v1\n"); }));
            assert( throws( []{ toml::parse( "a =\f1\n"); }));
         }

         void arrays()
         {
            // an empty array is a value
            assert( toml::elegant::write( json::parse( R"({"e":[]})")) == "e = []\n");

            // empty and mixed arrays within an array of tables
            detail::same( R"({"t":[{"e":[],"s":{"k":1}}]})");
            detail::same( R"({"t":[{"m":[1,{"k":2}],"s":{"k":1}}]})");
         }

         void order()
         {
            // tables before the last value are written as dotted keys to keep the order
            assert( toml::compact::write( json::parse( R"({"server":{"host":"x","port":8080},"debug":true,"db":{"name":"y"}})")) ==
               "server.host = \"x\"\nserver.port = 8080\ndebug = true\n\n[db]\nname = \"y\"\n");
            assert( toml::compact::write( json::parse( R"({"t":[{"s":{"k":1},"v":2}]})")) == "\n[[t]]\ns.k = 1\nv = 2\n");

            detail::same( R"({"server":{"host":"x","port":8080},"debug":true,"db":{"name":"y"}})");
            detail::same( R"({"a":{"b":{"c":1},"d":{}},"e":[{"k":1}],"f":2})");
            detail::same( R"({"t":[{"s":{"k":1},"v":2},{"v":3}]})");
         }

      } // cases

      void all()
      {
         cases::parse();
         cases::elegant();
         cases::timestamp();
         cases::write();
         cases::strict_gentle();
         cases::binary();
         cases::empty_inline_table();
         cases::duplicate_key();
         cases::whitespace();
         cases::arrays();
         cases::order();
      }
   } // toml::test


   namespace yaml::test 
   {
      namespace cases
      {
         void parse()
         {
            // nested map with directives, comments, blank lines, null, sequences, quoted strings
            {
               const std::string_view source = R"(#this is a YAML document
%YAML 1.2
a: 123
# this is a comment
 
b:
  ba:  22
  bb:  
    ca: 333
  bc: 3.14
c: 24
d: null
e:
  - 1
  - 2
  - 3
f: 'hello world'
g: "hello\nworld")";

               const auto document = yaml::parse( source);

               assert( document.is_object());
               assert( document.at( "a").as_integer() == 123);
               assert( document.at( "b").at( "ba").as_integer() == 22);
               assert( document.at( "b").at( "bb").at( "ca").as_integer() == 333);
               assert( document.at( "b").at( "bc").as_decimal() == 3.14);
               assert( document.at( "c").as_integer() == 24);
               assert( document.at( "d").is_null());
               assert( document.at( "e").is_array());
               assert( document.at( "e").as_array().size() == 3);
               assert( document.at( "e").at( 1).as_integer() == 2);
               assert( document.at( "f").as_string() == "hello world");
               assert( document.at( "g").as_string() == "hello\nworld");
            }

            // same-line value, nested value and implicit null
            {
               const auto inline_value = yaml::parse( "a: 123\n");
               assert( inline_value.at( "a").as_integer() == 123);

               const auto nested_value = yaml::parse( "a:\n  b: true\n");
               assert( nested_value.at( "a").at( "b").as_boolean());

               const auto implicit_null = yaml::parse( "a:\nb: true\n");
               assert( implicit_null.at( "a").is_null());
               assert( implicit_null.at( "b").as_boolean());
            }

            // document boundary: stop at ... and ---
            {
               const auto d1 = yaml::parse( "a: 1\n...\nb: 2\n");
               assert( d1.at( "a").as_integer() == 1);
               assert( ! d1.as_object().contains( "b"));

               const auto d2 = yaml::parse( "a: 1\n---\nb: 2\n");
               assert( d2.at( "a").as_integer() == 1);
               assert( ! d2.as_object().contains( "b"));
            }

            // null documents
            {
               assert( yaml::parse( "...\n").is_null());
               assert( yaml::parse( "---\n...\n").is_null());
               assert( yaml::parse( "---\nnull\n").is_null());
            }

            // empty stream yields 0 documents
            {
               assert( yaml::all::parse( "").size() == 0);
               assert( yaml::all::parse( "# just a comment\n").size() == 0);
            }

            // all::parse multi-document stream
            {
               const auto docs = yaml::all::parse( "a: 1\n---\nb: 2\n");
               assert( docs.size() == 2);
               assert( docs.at( 0).at( "a").as_integer() == 1);
               assert( docs.at( 1).at( "b").as_integer() == 2);
            }

            // ~ as null
            { const auto t = yaml::parse( "a: ~\n"); assert( t.at( "a").is_null()); }

            // boolean variants
            { const auto t = yaml::parse( "a: True\n");  assert( t.at( "a").as_boolean() == true); }
            { const auto t = yaml::parse( "a: TRUE\n");  assert( t.at( "a").as_boolean() == true); }
            { const auto t = yaml::parse( "a: False\n"); assert( t.at( "a").as_boolean() == false); }
            { const auto t = yaml::parse( "a: FALSE\n"); assert( t.at( "a").as_boolean() == false); }

            // hex and octal integers
            { const auto t = yaml::parse( "a: 0x1F\n"); assert( t.at( "a").as_integer() == 31); }
            { const auto t = yaml::parse( "a: 0o17\n"); assert( t.at( "a").as_integer() == 15); }

            // special float values
            { const auto t = yaml::parse( "a: .inf\n");  assert( std::isinf( t.at( "a").as_decimal()) && t.at( "a").as_decimal() > 0); }
            { const auto t = yaml::parse( "a: +.inf\n"); assert( std::isinf( t.at( "a").as_decimal()) && t.at( "a").as_decimal() > 0); }
            { const auto t = yaml::parse( "a: -.inf\n"); assert( std::isinf( t.at( "a").as_decimal()) && t.at( "a").as_decimal() < 0); }
            { const auto t = yaml::parse( "a: .nan\n");  assert( std::isnan( t.at( "a").as_decimal())); }

         }

         void flow()
         {
            // inline mapping — quoted keys
            {
               const auto target = yaml::parse( "point: {\"x\": 1, \"y\": 2}\n");
               assert( target.at( "point").at( "x").as_integer() == 1);
               assert( target.at( "point").at( "y").as_integer() == 2);
            }

            // inline mapping — bare keys and bare scalar values
            {
               const auto target = yaml::parse( "p: {x: 1, y: 2}\n");
               assert( target.at( "p").at( "x").as_integer() == 1);
               assert( target.at( "p").at( "y").as_integer() == 2);
            }

            // bare values: null, bool, float, string
            {
               const auto target = yaml::parse( "a: {n: ~, b: true, f: 3.14, s: hello}\n");
               assert( target.at( "a").at( "n").is_null());
               assert( target.at( "a").at( "b").as_boolean() == true);
               assert( target.at( "a").at( "f").as_decimal() == 3.14);
               assert( target.at( "a").at( "s").as_string() == "hello");
            }

            // bare values: special floats
            {
               const auto target = yaml::parse( "a: {x: .nan, y: .inf, z: -.inf}\n");
               assert( std::isnan( target.at( "a").at( "x").as_decimal()));
               assert( std::isinf( target.at( "a").at( "y").as_decimal()) && target.at( "a").at( "y").as_decimal() > 0);
               assert( std::isinf( target.at( "a").at( "z").as_decimal()) && target.at( "a").at( "z").as_decimal() < 0);
            }

            // inline sequence — bare scalars
            {
               const auto target = yaml::parse( "a: [1, 2, 3]\n");
               assert( target.at( "a").as_array().size() == 3);
               assert( target.at( "a").at( 0).as_integer() == 1);
               assert( target.at( "a").at( 2).as_integer() == 3);
            }

            // inline sequence — mixed bare types
            {
               const auto target = yaml::parse( "a: [true, ~, 3.14, hello]\n");
               assert( target.at( "a").at( 0).as_boolean() == true);
               assert( target.at( "a").at( 1).is_null());
               assert( target.at( "a").at( 2).as_decimal() == 3.14);
               assert( target.at( "a").at( 3).as_string() == "hello");
            }

            // inline sequence — quoted strings
            {
               const auto target = yaml::parse( "tags: [\"web\", \"api\", \"v2\"]\n");
               assert( target.at( "tags").as_array().size() == 3);
               assert( target.at( "tags").at( 0).as_string() == "web");
               assert( target.at( "tags").at( 2).as_string() == "v2");
            }

            // nested flow
            {
               const auto target = yaml::parse( "server: {\"host\": \"localhost\", \"port\": 8080, \"tags\": [\"web\", \"api\"]}\n");
               assert( target.at( "server").at( "host").as_string() == "localhost");
               assert( target.at( "server").at( "port").as_integer() == 8080);
               assert( target.at( "server").at( "tags").at( 1).as_string() == "api");
            }

            // nested flow — bare keys
            {
               const auto target = yaml::parse( "s: {host: localhost, port: 8080, tags: [web, api]}\n");
               assert( target.at( "s").at( "host").as_string() == "localhost");
               assert( target.at( "s").at( "port").as_integer() == 8080);
               assert( target.at( "s").at( "tags").at( 1).as_string() == "api");
            }

            // mixed block and flow
            {
               const std::string_view source = R"(
name: example
config: {"debug": true, "timeout": 30}
items: [1, 2, 3]
)";
               const auto target = yaml::parse( source);
               assert( target.at( "name").as_string() == "example");
               assert( target.at( "config").at( "debug").as_boolean() == true);
               assert( target.at( "config").at( "timeout").as_integer() == 30);
               assert( target.at( "items").as_array().size() == 3);
               assert( target.at( "items").at( 1).as_integer() == 2);
            }

            // flow::write object roundtrip
            {
               node source;
               source[ "x"] = 1;
               source[ "y"] = 2;

               const auto text = yaml::compact::write( source);
               const auto target = yaml::parse( text);
               assert( target.at( "x").as_integer() == 1);
               assert( target.at( "y").as_integer() == 2);
            }

            // flow::write array roundtrip
            {
               node source;
               source[ 0] = "web";
               source[ 1] = "api";
               source[ 2] = "v2";

               const auto text = yaml::compact::write( source);
               const auto target = yaml::parse( text);
               assert( target.as_array().size() == 3);
               assert( target.at( 0).as_string() == "web");
               assert( target.at( 2).as_string() == "v2");
            }

            // flow::write nested roundtrip
            {
               node source;
               source[ "host"] = "localhost";
               source[ "port"] = 8080;
               source[ "tags"][ 0] = "web";
               source[ "tags"][ 1] = "api";

               const auto text = yaml::compact::write( source);
               const auto target = yaml::parse( text);
               assert( target.at( "host").as_string() == "localhost");
               assert( target.at( "port").as_integer() == 8080);
               assert( target.at( "tags").at( 1).as_string() == "api");
            }

            // trailing comma — object
            {
               const auto target = yaml::parse( "p: {x: 1, y: 2,}\n");
               assert( target.at( "p").at( "x").as_integer() == 1);
               assert( target.at( "p").at( "y").as_integer() == 2);
            }

            // trailing comma — array
            {
               const auto target = yaml::parse( "a: [1, 2, 3,]\n");
               assert( target.at( "a").as_array().size() == 3);
               assert( target.at( "a").at( 2).as_integer() == 3);
            }

            // multiline flow object
            {
               const std::string_view source = R"(
point: {
  x: 1,
  y: 2
}
)";
               const auto target = yaml::parse( source);
               assert( target.at( "point").at( "x").as_integer() == 1);
               assert( target.at( "point").at( "y").as_integer() == 2);
            }

            // multiline flow array
            {
               const std::string_view source = R"(
items: [
  1,
  2,
  3
]
)";
               const auto target = yaml::parse( source);
               assert( target.at( "items").as_array().size() == 3);
               assert( target.at( "items").at( 0).as_integer() == 1);
               assert( target.at( "items").at( 2).as_integer() == 3);
            }

            // flow style: comments inside [...] and {...} are accepted
            {
               const auto target = yaml::parse( "a: [1, # comment\n 2]\n");
               assert( target.at( "a").as_array().size() == 2);
               assert( target.at( "a").at( 1).as_integer() == 2);
            }
            {
               const auto target = yaml::parse( "a: {x: 1, # comment\n y: 2}\n");
               assert( target.at( "a").at( "y").as_integer() == 2);
            }
         }

         void write()
         {
            // flat map
            {
               node source;
               source[ "a"] = nullptr;
               source[ "b"] = true;
               source[ "c"] = -42;
               source[ "d"] = 3.14;
               source[ "e"] = "hello";

               const auto target = yaml::parse( yaml::write( source));
               assert( target.at( "a").is_null());
               assert( target.at( "b").as_boolean() == true);
               assert( target.at( "c").as_integer() == -42);
               assert( target.at( "d").as_decimal() == 3.14);
               assert( target.at( "e").as_string() == "hello");
            }

            // nested map
            {
               node source;
               source[ "outer"][ "inner"] = 42;
               source[ "outer"][ "flag"] = false;

               const auto target = yaml::parse( yaml::write( source));
               assert( target.at( "outer").at( "inner").as_integer() == 42);
               assert( target.at( "outer").at( "flag").as_boolean() == false);
            }

            // array of scalars
            {
               node source;
               source[ "items"][ 0] = 1;
               source[ "items"][ 1] = 2;
               source[ "items"][ 2] = 3;

               const auto target = yaml::parse( yaml::write( source));
               assert( target.at( "items").as_array().size() == 3);
               assert( target.at( "items").at( 0).as_integer() == 1);
               assert( target.at( "items").at( 2).as_integer() == 3);
            }

            // array of maps
            {
               node source;
               source[ "servers"][ 0][ "host"] = "db1";
               source[ "servers"][ 0][ "port"] = 5432;
               source[ "servers"][ 1][ "host"] = "db2";
               source[ "servers"][ 1][ "port"] = 5433;

               const auto target = yaml::parse( yaml::write( source));
               assert( target.at( "servers").as_array().size() == 2);
               assert( target.at( "servers").at( 0).at( "host").as_string() == "db1");
               assert( target.at( "servers").at( 1).at( "port").as_integer() == 5433);
            }

            // inf/nan roundtrip
            {
               node source;
               source[ "a"] = std::numeric_limits< node::decimal>::infinity();
               source[ "b"] = -std::numeric_limits< node::decimal>::infinity();
               source[ "c"] = std::numeric_limits< node::decimal>::quiet_NaN();

               const auto target = yaml::parse( yaml::write( source));
               assert( std::isinf( target.at( "a").as_decimal()) && target.at( "a").as_decimal() > 0);
               assert( std::isinf( target.at( "b").as_decimal()) && target.at( "b").as_decimal() < 0);
               assert( std::isnan( target.at( "c").as_decimal()));
            }

            // key that needs quoting
            {
               node source;
               source[ "my key"] = 42;

               const auto target = yaml::parse( yaml::write( source));
               assert( target.at( "my key").as_integer() == 42);
            }
         }

         void block()
         {
            // sibling section after array of maps
            {
               const std::string_view source = R"(
domain:
   groups:
      -  name: A
      -  name: B
   servers:
      -  alias: a
         path: /tmp/server
)";
               const auto target = yaml::parse( source);
               assert( target.at( "domain").at( "groups").as_array().size() == 2);
               assert( target.at( "domain").at( "groups").at( 1).at( "name").as_string() == "B");
               assert( target.at( "domain").at( "servers").as_array().size() == 1);
               assert( target.at( "domain").at( "servers").at( 0).at( "alias").as_string() == "a");
            }

            // roundtrip keeps sibling sections out of the preceding array item
            {
               const std::string_view source = R"(
domain:
   groups:
      -  name: A
         dependencies: [ user]
      -  name: B
         enabled: false
         dependencies: [ B]
   servers:
      -  alias: a
         path: /tmp/a
         memberships: [ A]
         instances: 2
         restart: true
      -  alias: b
         path: /tmp/b
         memberships: [ B]
         instances: 2
   executables:
      -  alias: t
         path: sleep
         arguments: [ 60]
         memberships: [ A]
         instances: 0
         restart: true
      -  alias: x
         path: sleep
         instances: 2
         arguments: [ 60]
         memberships: [ A]
)";

               const auto roundtrip = yaml::parse( yaml::write( yaml::parse( source)));
               const auto& domain = roundtrip.at( "domain");
               const auto& groups = domain.at( "groups").as_array();
               const auto& servers = domain.at( "servers").as_array();
               const auto& executables = domain.at( "executables").as_array();

               assert( groups.size() == 2);
               assert( groups.at( 0).at( "name").as_string() == "A");
               assert( groups.at( 1).at( "name").as_string() == "B");
               assert( ! groups.at( 1)( "servers"));

               assert( servers.size() == 2);
               assert( servers.at( 0).at( "alias").as_string() == "a");
               assert( servers.at( 1).at( "alias").as_string() == "b");

               assert( executables.size() == 2);
               assert( executables.at( 0).at( "alias").as_string() == "t");
               assert( executables.at( 1).at( "alias").as_string() == "x");
            }

            // sibling after nested map — provokes dent clobbering
            {
               const std::string_view source = R"(
a:
  x: 1
  y: 2
b: 3
)";
               const auto target = yaml::parse( source);
               assert( target.at( "a").at( "x").as_integer() == 1);
               assert( target.at( "a").at( "y").as_integer() == 2);
               assert( target.at( "b").as_integer() == 3);
            }

            // deeply nested maps followed by siblings at every level
            {
               const std::string_view source = R"(
outer:
  inner:
    deep: 42
    deep2: 99
  sibling: hello
top: world
)";
               const auto target = yaml::parse( source);
               assert( target.at( "outer").at( "inner").at( "deep").as_integer() == 42);
               assert( target.at( "outer").at( "inner").at( "deep2").as_integer() == 99);
               assert( target.at( "outer").at( "sibling").as_string() == "hello");
               assert( target.at( "top").as_string() == "world");
            }

            // literal: preserves newlines, clip (default)
            {
               const auto target = yaml::parse( "key: |\n  hello\n  world\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello\nworld\n");
               assert( target.at( "next").as_integer() == 1);
            }

            // literal: strip chomping
            {
               const auto target = yaml::parse( "key: |-\n  hello\n  world\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello\nworld");
            }

            // literal: keep chomping
            {
               const auto target = yaml::parse( "key: |+\n  hello\n  world\n\n\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello\nworld\n\n\n");
            }

            // folded: newlines become spaces, clip
            {
               const auto target = yaml::parse( "key: >\n  hello\n  world\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello world\n");
            }

            // folded: blank line becomes newline
            {
               const auto target = yaml::parse( "key: >\n  hello\n\n  world\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello\nworld\n");
            }

            // literal with leading blank lines
            {
               const auto target = yaml::parse( "key: |\n\n  hello\nnext: 1\n");
               assert( target.at( "key").as_string() == "\nhello\n");
            }

            // literal with # inside (not a comment)
            {
               const auto target = yaml::parse( "key: |\n  hello\n  # not a comment\n  world\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello\n# not a comment\nworld\n");
            }

            // nested block scalar
            {
               const auto target = yaml::parse( "a:\n  b: |\n    hello\n    world\n  c: 42\n");
               assert( target.at( "a").at( "b").as_string() == "hello\nworld\n");
               assert( target.at( "a").at( "c").as_integer() == 42);
            }

            // folded: strip chomping
            {
               const auto target = yaml::parse( "key: >-\n  hello\n  world\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello world");
            }

            // folded: keep chomping
            {
               const auto target = yaml::parse( "key: >+\n  hello\n  world\n\n\nnext: 1\n");
               assert( target.at( "key").as_string() == "hello world\n\n\n");
            }
         }

         void tagged()
         {
            // !!str plain — coerces non-string types to string
            { const auto t = yaml::parse( "key: !!str 123\n");   assert( t.at( "key").as_string() == "123"); }
            { const auto t = yaml::parse( "key: !!str true\n");  assert( t.at( "key").as_string() == "true"); }
            { const auto t = yaml::parse( "key: !!str hello\n"); assert( t.at( "key").as_string() == "hello"); }

            // !!str quoted
            { const auto t = yaml::parse( "key: !!str \"hello\"\n"); assert( t.at( "key").as_string() == "hello"); }
            { const auto t = yaml::parse( "key: !!str 'hello'\n");   assert( t.at( "key").as_string() == "hello"); }

            // !!null — all valid representations
            { const auto t = yaml::parse( "key: !!null\n");       assert( t.at( "key").is_null()); }
            { const auto t = yaml::parse( "key: !!null ~\n");     assert( t.at( "key").is_null()); }
            { const auto t = yaml::parse( "key: !!null null\n");  assert( t.at( "key").is_null()); }
            { const auto t = yaml::parse( "key: !!null Null\n");  assert( t.at( "key").is_null()); }
            { const auto t = yaml::parse( "key: !!null NULL\n");  assert( t.at( "key").is_null()); }

            // !!bool — all core schema variants
            { const auto t = yaml::parse( "key: !!bool true\n");  assert( t.at( "key").as_boolean() == true); }
            { const auto t = yaml::parse( "key: !!bool True\n");  assert( t.at( "key").as_boolean() == true); }
            { const auto t = yaml::parse( "key: !!bool TRUE\n");  assert( t.at( "key").as_boolean() == true); }
            { const auto t = yaml::parse( "key: !!bool false\n"); assert( t.at( "key").as_boolean() == false); }
            { const auto t = yaml::parse( "key: !!bool False\n"); assert( t.at( "key").as_boolean() == false); }
            { const auto t = yaml::parse( "key: !!bool FALSE\n"); assert( t.at( "key").as_boolean() == false); }

            // !!int — decimal, negative, hex, octal
            { const auto t = yaml::parse( "key: !!int 42\n");    assert( t.at( "key").as_integer() == 42); }
            { const auto t = yaml::parse( "key: !!int -7\n");    assert( t.at( "key").as_integer() == -7); }
            { const auto t = yaml::parse( "key: !!int 0x1F\n");  assert( t.at( "key").as_integer() == 31); }
            { const auto t = yaml::parse( "key: !!int 0o17\n");  assert( t.at( "key").as_integer() == 15); }

            // !!float — decimal, integer coerced, special values
            { const auto t = yaml::parse( "key: !!float 3.14\n");  assert( t.at( "key").as_decimal() == 3.14); }
            { const auto t = yaml::parse( "key: !!float 123\n");   assert( t.at( "key").as_decimal() == 123.0); }
            { const auto t = yaml::parse( "key: !!float .inf\n");  assert( std::isinf( t.at( "key").as_decimal()) && t.at( "key").as_decimal() > 0); }
            { const auto t = yaml::parse( "key: !!float -.inf\n"); assert( std::isinf( t.at( "key").as_decimal()) && t.at( "key").as_decimal() < 0); }
            { const auto t = yaml::parse( "key: !!float .nan\n");  assert( std::isnan( t.at( "key").as_decimal())); }

            // error cases
            assert( throws( []{ yaml::parse( "key: !!bool 1\n"); }));
            assert( throws( []{ yaml::parse( "key: !!int 3.14\n"); }));
            assert( throws( []{ yaml::parse( "key: !!null banana\n"); }));
            assert( throws( []{ yaml::parse( "key: !!foo bar\n"); }));
         }

         void anchor()
         {
            // scalar anchor and alias
            {
               const auto t = yaml::parse( "a: &x 42\nb: *x\n");
               assert( t.at( "a").as_integer() == 42);
               assert( t.at( "b").as_integer() == 42);
            }

            // string anchor
            {
               const auto t = yaml::parse( "a: &x hello\nb: *x\n");
               assert( t.at( "a").as_string() == "hello");
               assert( t.at( "b").as_string() == "hello");
            }

            // alias is independent copy
            {
               const auto t = yaml::parse( "a: &x 1\nb: *x\nc: *x\n");
               assert( t.at( "a").as_integer() == 1);
               assert( t.at( "b").as_integer() == 1);
               assert( t.at( "c").as_integer() == 1);
            }

            // anchor on flow sequence
            {
               const auto t = yaml::parse( "a: &x [1, 2, 3]\nb: *x\n");
               assert( t.at( "a").as_array().size() == 3);
               assert( t.at( "b").as_array().size() == 3);
               assert( t.at( "b").at( 1).as_integer() == 2);
            }

            // anchor on flow mapping
            {
               const auto t = yaml::parse( "a: &x {\"p\": 1, \"q\": 2}\nb: *x\n");
               assert( t.at( "a").at( "p").as_integer() == 1);
               assert( t.at( "b").at( "q").as_integer() == 2);
            }

            // anchor overwrite: last definition wins
            {
               const auto t = yaml::parse( "a: &x 1\nb: &x 2\nc: *x\n");
               assert( t.at( "c").as_integer() == 2);
            }

            // alias before anchor is undefined
            assert( throws( []{ yaml::parse( "a: *x\nb: &x 1\n"); }));

            // anchors cleared between documents
            assert( throws( []{ yaml::all::parse( "a: &x 1\n---\nb: *x\n"); }));

            // block mapping anchor not supported
            assert( throws( []{ yaml::parse( "a: &x\n  p: 1\nb: *x\n"); }));

            // unknown alias error
            assert( throws( []{ yaml::parse( "a: *unknown\n"); }));
         }

         void timestamp()
         {
            using namespace std::chrono_literals;

            // write local date via elegant yaml
            {
               const auto text = yaml::write( node::instant( std::chrono::local_days{ 1970y/std::chrono::May/2}));
               assert( text.contains( "!!timestamp"));
               assert( text.contains( "1970-05-02"));
            }

            // write world datetime via elegant yaml
            {
               const auto text = yaml::write( node::instant( node::zoned_datetime{ std::chrono::sys_days{ 1970y/std::chrono::May/2} + 18h + 30min}));
               assert( text.contains( "!!timestamp"));
               assert( text.contains( "1970-05-02T18:30:00"));
            }

         }

         void strict_gentle()
         {
            const node source = core::help::transform::instant( "12:30:00").value();

            // strict: check throws on local_time
            try { yaml::check( source); assert( false); }
            catch( const std::invalid_argument&) {}

            // gentle: writes local_time as bare value (parses back as string)
            const auto text = yaml::elegant::write( source);
            assert( yaml::parse( text).is_string());
         }

         void binary()
         {
            const node::binary hello{ std::byte{0x48}, std::byte{0x65}, std::byte{0x6C}, std::byte{0x6C}, std::byte{0x6F}};

            // elegant write emits !!binary literal block
            { 
               node source = hello;
               const auto text = yaml::write( source);
               assert( text.contains( "!!binary"));
               assert( text.contains( "SGVsbG8=")); 
            }

            // compact write emits !!binary when node is binary directly
            { 
               node source = hello;
               const auto text = yaml::compact::write( source);
               assert( text.contains( "!!binary"));
               assert( text.contains( "SGVsbG8=")); 
            }
         }

         void duplicate_key()
         {
            // repeated keys are invalid
            assert( throws( []{ yaml::check( yaml::parse( "a: 1\na: 2\n")); }));
            assert( throws( []{ yaml::check( yaml::parse( "x:\n  y: 1\n  y: 2\n")); }));
            assert( throws( []{ yaml::check( yaml::parse( "{a: 1, a: 2}\n")); }));

            // similar but valid
            {
               const auto map = yaml::check( yaml::parse( "x:\n  y: 1\nz:\n  y: 2\n"));
               assert( map.at( "x").at( "y").as_integer() == 1);
               assert( map.at( "z").at( "y").as_integer() == 2);
            }

            {
               const auto list = yaml::check( yaml::parse( "- a: 1\n- a: 2\n"));
               assert( list.at( 0).at( "a").as_integer() == 1);
               assert( list.at( 1).at( "a").as_integer() == 2);
            }
         }

      } // cases

      void all()
      {
         cases::parse();
         cases::flow();
         cases::write();
         cases::block();
         cases::tagged();
         cases::anchor();
         cases::timestamp();
         cases::strict_gentle();
         cases::binary();
         cases::duplicate_key();
      }

   } // yaml::test

      namespace cbor::test
      {
         namespace cases
         {
            namespace detail
            {
               // helper: build expected wire bytes from a brace-enclosed list of integers
               auto bytes( std::initializer_list< unsigned> values)
               {
                  std::vector< std::byte> result;
                  result.reserve( values.size());
                  for( const auto value : values)
                     result.push_back( static_cast< std::byte>( value));
                  return result;
               }

               auto roundtrip( const node& node)
               {
                  const auto source = cbor::write( node);
                  const auto target = cbor::write( cbor::parse( source));
                  assert( source == target);
               }
            } // detail

            void roundtrip()
            {
               detail::roundtrip( nullptr);
               detail::roundtrip( true);
               detail::roundtrip( false);
               detail::roundtrip( 42L);
               detail::roundtrip( -1000L);
               detail::roundtrip( 3.14);
               detail::roundtrip( "hello world");

               const node::binary blob{
                  std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0xFF}};
               detail::roundtrip( node{ blob});

               node nested;
               nested[ "aaa"] = nullptr;
               nested[ "bbb"] = true;
               nested[ "ccc"] = -42L;
               nested[ "ddd"] = 3.14;
               nested[ "eee"] = "qwerty";
               nested[ "fff"][ 0] = 123456L;
               nested[ "ggg"][ "xxx"] = 123L;
               nested[ "ggg"][ "yyy"] = 456L;
               nested[ "ggg"][ "zzz"] = 789L;
               detail::roundtrip( nested);

               // chrono: local_date via tag 100 (packed)
               detail::roundtrip( core::help::transform::instant( "2025-01-01").value());
               // chrono: zoned_datetime via tag 1 (packed)
               detail::roundtrip( core::help::transform::instant( "2025-01-01T12:34:56+00:00").value());
            }

            void simples()
            {
               using detail::bytes;

               assert( cbor::write( node{ nullptr})       == bytes({ 0xF6}));
               assert( cbor::write( node{ false})         == bytes({ 0xF4}));
               assert( cbor::write( node{ true})          == bytes({ 0xF5}));
            }

            void integers()
            {
               using detail::bytes;

               assert( cbor::write( node{ 0L})            == bytes({ 0x00}));
               assert( cbor::write( node{ 23L})           == bytes({ 0x17}));
               assert( cbor::write( node{ 24L})           == bytes({ 0x18, 0x18}));
               assert( cbor::write( node{ 100L})          == bytes({ 0x18, 0x64}));
               assert( cbor::write( node{ 1000L})         == bytes({ 0x19, 0x03, 0xE8}));
               assert( cbor::write( node{ 1000000L})      == bytes({ 0x1A, 0x00, 0x0F, 0x42, 0x40}));

               assert( cbor::write( node{ -1L})           == bytes({ 0x20}));
               assert( cbor::write( node{ -24L})          == bytes({ 0x37}));
               assert( cbor::write( node{ -100L})         == bytes({ 0x38, 0x63}));
               assert( cbor::write( node{ -1000L})        == bytes({ 0x39, 0x03, 0xE7}));
            }

            void decimals()
            {
               using detail::bytes;

               // 1.5 as IEEE 754 double = 0x3FF8000000000000
               assert( cbor::write( node{ 1.5})           == bytes({ 0xFB, 0x3F, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}));
            }

            void strings()
            {
               using detail::bytes;

               assert( cbor::write( node{ ""})            == bytes({ 0x60}));
               assert( cbor::write( node{ "a"})           == bytes({ 0x61, 0x61}));
               assert( cbor::write( node{ "IETF"})        == bytes({ 0x64, 0x49, 0x45, 0x54, 0x46}));
            }

            void binaries()
            {
               using detail::bytes;

               const node::binary blob{
                  std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0x03}, std::byte{ 0x04}};

               assert( cbor::write( node{ blob})          == bytes({ 0x44, 0x01, 0x02, 0x03, 0x04}));
            }

            void arrays()
            {
               using detail::bytes;

               assert( cbor::write( node{ node::array{}}) == bytes({ 0x80}));

               node source = node::array{};
               source[ 0] = 1L;
               source[ 1] = 2L;
               source[ 2] = 3L;
               assert( cbor::write( source)               == bytes({ 0x83, 0x01, 0x02, 0x03}));
            }

            void objects()
            {
               using detail::bytes;

               assert( cbor::write( node{ node::object{}}) == bytes({ 0xA0}));

               node source;
               source[ "a"] = 1L;
               source[ "b"][ 0] = 2L;
               source[ "b"][ 1] = 3L;
               // map(2) "a":1 "b":[2,3]
               assert( cbor::write( source)               == bytes({ 0xA2, 0x61, 0x61, 0x01, 0x61, 0x62, 0x82, 0x02, 0x03}));
            }

            void instants()
            {
               using detail::bytes;

               // local_date -> tag 1004 + text "2025-01-01"
               {
                  node source;
                  source[ "d"] = core::help::transform::instant( "2025-01-01").value();
                  const auto wire = cbor::verbose::write( source);
                  // {"d": tag(1004) "2025-01-01"}
                  // A1 61 64                       map(1) "d"
                  // D9 03 EC                       tag 1004
                  // 6A 32 30 32 35 2D 30 31 2D 30 31    text(10) "2025-01-01"
                  assert( wire == bytes({ 0xA1, 0x61, 0x64,
                                          0xD9, 0x03, 0xEC,
                                          0x6A, 0x32, 0x30, 0x32, 0x35, 0x2D, 0x30, 0x31, 0x2D, 0x30, 0x31}));
               }

               // strict: check throws on local_time / local_datetime
               {
                  node source;
                  source[ "t"] = core::help::transform::instant( "12:34:56").value();
                  assert( throws( [&]{ cbor::check( source); }));
               }
               {
                  node source;
                  source[ "t"] = core::help::transform::instant( "2025-01-01T12:34:56").value();
                  assert( throws( [&]{ cbor::check( source); }));
               }

               // gentle: local_time / local_datetime written as bare text (no tag)
               {
                  node source;
                  source[ "t"] = core::help::transform::instant( "12:34:56").value();
                  const auto wire = cbor::verbose::write( source);
                  // A1 61 74 68 31 32 3A 33 34 3A 35 36
                  assert( wire == bytes({ 0xA1, 0x61, 0x74,
                                          0x68, 0x31, 0x32, 0x3A, 0x33, 0x34, 0x3A, 0x35, 0x36}));
               }
            }

            void parsing()
            {
               using detail::bytes;

               // uint16 holding 1, which would fit in the initial byte
               assert( cbor::parse( bytes({ 0x19, 0x00, 0x01})).as_integer() == 1);
               // indefinite text with the chunks "a" and "b", then break
               assert( cbor::parse( bytes({ 0x7F, 0x61, 0x61, 0x61, 0x62, 0xFF})).as_string() == "ab");
               // indefinite array [1, 2], then break
               assert( cbor::parse( bytes({ 0x9F, 0x01, 0x02, 0xFF})).as_array().size() == 2);

               // uint64 holding 2^63, which does not fit in a long
               assert( throws( []{ cbor::parse( bytes({ 0x1B, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00})); }));
            }

            void sources()
            {
               // strings and binaries larger than the internal buffer of non contiguous sources
               node source;
               source[ "text"] = std::string( core::load::pipe::gage * 3, 'x');
               source[ "blob"] = node::binary( core::load::pipe::gage * 2 + 1, std::byte{ 0x2A});

               const auto data = cbor::write( source);

               const std::deque< std::byte> deque{ data.begin(), data.end()};
               assert( cbor::write( cbor::parse( deque)) == data);

               const std::list< std::byte> list{ data.begin(), data.end()};
               assert( cbor::write( cbor::parse( list)) == data);

               const std::forward_list< std::byte> forward{ data.begin(), data.end()};
               assert( cbor::write( cbor::parse( forward)) == data);
            }
         } // cases

         void all()
         {
            cases::simples();
            cases::integers();
            cases::decimals();
            cases::strings();
            cases::binaries();
            cases::arrays();
            cases::objects();
            cases::instants();
            cases::roundtrip();
            cases::parsing();
            cases::sources();
         }
      } // cbor::test

   namespace pack::test
   {
      namespace cases
      {
         namespace detail
         {
            // helper: build expected wire bytes from a brace-enclosed list of integers
            auto bytes( std::initializer_list< unsigned> values)
            {
               std::vector< std::byte> result;
               result.reserve( values.size());
               for( const auto value : values)
                  result.push_back( static_cast< std::byte>( value));
               return result;
            }

            // helper: a zoned datetime at the given offset from the Unix epoch
            auto timestamp( std::chrono::milliseconds since_epoch)
            {
               return node{ node::zoned_datetime{ std::chrono::sys_time< std::chrono::milliseconds>{ since_epoch}}};
            }

            auto roundtrip( const node& node)
            {
               const auto source = pack::write( node);
               const auto target = pack::write( pack::parse( source));
               assert( source == target);
            }
         } // detail

         void roundtrip()
         {
            detail::roundtrip( nullptr);
            detail::roundtrip( true);
            detail::roundtrip( false);

            // positive fixint, uint8, uint16, uint32, uint64
            detail::roundtrip( 127L);
            detail::roundtrip( 128L);
            detail::roundtrip( 256L);
            detail::roundtrip( 65536L);
            detail::roundtrip( 4294967296L);
            detail::roundtrip( std::numeric_limits< node::integer>::max());

            // negative fixint, sint8, sint16, sint32, sint64
            detail::roundtrip( -32L);
            detail::roundtrip( -33L);
            detail::roundtrip( -129L);
            detail::roundtrip( -32769L);
            detail::roundtrip( -2147483649L);
            detail::roundtrip( std::numeric_limits< node::integer>::min());

            // float32, float64
            detail::roundtrip( 1.5);
            detail::roundtrip( 3.14);

            // fixstr, str8, str16, str32
            detail::roundtrip( "hello world");
            detail::roundtrip( std::string( 32, 'x'));
            detail::roundtrip( std::string( 256, 'x'));
            detail::roundtrip( std::string( 65536, 'x'));

            // bin8, bin16
            const node::binary blob{
               std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0xFF}};
            detail::roundtrip( node{ blob});
            detail::roundtrip( node{ node::binary( 256)});

            // fixarray, array16
            node items = node::array{};
            for( long index = 0; index < 16; ++index)
               items[ index] = index;
            detail::roundtrip( items);

            // fixmap, map16
            node names;
            for( long index = 0; index < 16; ++index)
               names[ std::format( "key{}", index)] = index;
            detail::roundtrip( names);

            node nested;
            nested[ "aaa"] = nullptr;
            nested[ "bbb"] = true;
            nested[ "ccc"] = -42L;
            nested[ "ddd"] = 3.14;
            nested[ "eee"] = "qwerty";
            nested[ "fff"][ 0] = 123456L;
            nested[ "ggg"][ "xxx"] = 123L;
            nested[ "ggg"][ "yyy"] = 456L;
            nested[ "ggg"][ "zzz"] = 789L;
            detail::roundtrip( nested);

            // timestamp32, timestamp64, timestamp96
            detail::roundtrip( core::help::transform::instant( "2025-01-01T12:34:56+00:00").value());
            detail::roundtrip( core::help::transform::instant( "2025-01-01T12:34:56.5+00:00").value());
            detail::roundtrip( core::help::transform::instant( "1960-01-01T12:34:56.5+00:00").value());
         }

         void parsing()
         {
            using detail::bytes;

            // uint16 holding 1, which would fit in a positive fixint
            assert( pack::parse( bytes({ 0xCD, 0x00, 0x01})).as_integer() == 1);
            // sint8 holding a positive 5
            assert( pack::parse( bytes({ 0xD0, 0x05})).as_integer() == 5);
            // float64 holding 1.5, which would fit in float32
            assert( pack::parse( bytes({ 0xCB, 0x3F, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00})).as_decimal() == 1.5);

            // uint64 holding 2^63, which does not fit in a long
            assert( throws( []{ pack::parse( bytes({ 0xCF, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00})); }));
         }

         void simples()
         {
            assert( pack::write( nullptr) == detail::bytes({ 0xC0}));
            assert( pack::write( false) == detail::bytes({ 0xC2}));
            assert( pack::write( true) == detail::bytes({ 0xC3}));
         }

         void integers()
         {
            assert( pack::write( 0L) == detail::bytes({ 0x00}));
            assert( pack::write( 127L) == detail::bytes({ 0x7F}));
            assert( pack::write( 128L) == detail::bytes({ 0xCC, 0x80}));
            assert( pack::write( 255L) == detail::bytes({ 0xCC, 0xFF}));
            assert( pack::write( 256L) == detail::bytes({ 0xCD, 0x01, 0x00}));
            assert( pack::write( 65536L) == detail::bytes({ 0xCE, 0x00, 0x01, 0x00, 0x00}));
            assert( pack::write( 4294967296L) == detail::bytes({ 0xCF, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00}));
            assert( pack::write( -1L) == detail::bytes({ 0xFF}));
            assert( pack::write( -32L) == detail::bytes({ 0xE0}));
            assert( pack::write( -33L) == detail::bytes({ 0xD0, 0xDF}));
            assert( pack::write( -128L) == detail::bytes({ 0xD0, 0x80}));
            assert( pack::write( -129L) == detail::bytes({ 0xD1, 0xFF, 0x7F}));
         }

         void decimals()
         {
            // 1.5 is exact as float32, 3.14 is not
            assert( pack::write( 1.5) == detail::bytes({ 0xCA, 0x3F, 0xC0, 0x00, 0x00}));
            assert( pack::write( 3.14) == detail::bytes({ 0xCB, 0x40, 0x09, 0x1E, 0xB8, 0x51, 0xEB, 0x85, 0x1F}));
         }

         void strings()
         {
            assert( pack::write( "") == detail::bytes({ 0xA0}));
            assert( pack::write( "a") == detail::bytes({ 0xA1, 0x61}));

            // 31 bytes is the last length that fits in fixstr
            const auto fixed = pack::write( std::string( 31, 'a'));
            assert( fixed.size() == 32 && fixed.front() == std::byte{ 0xBF});

            // 32 bytes needs the str8 header
            const auto str8 = pack::write( std::string( 32, 'a'));
            assert( str8.size() == 34 && str8[ 0] == std::byte{ 0xD9} && str8[ 1] == std::byte{ 0x20});
         }

         void binaries()
         {
            assert( pack::write( node{ node::binary{}}) == detail::bytes({ 0xC4, 0x00}));
            assert( pack::write( node{ node::binary{ std::byte{ 0x01}, std::byte{ 0x02}}}) == detail::bytes({ 0xC4, 0x02, 0x01, 0x02}));
         }

         void arrays()
         {
            assert( pack::write( node{ node::array{}}) == detail::bytes({ 0x90}));
            assert( pack::write( node{ node::array{ 1L, 2L}}) == detail::bytes({ 0x92, 0x01, 0x02}));

            // 16 elements do not fit in fixarray, so the array16 header is used
            node::array items;
            for( long value = 0; value < 16; ++value)
               items.push_back( value);

            const auto wire = pack::write( node{ items});
            assert( wire.size() == 19);
            assert( wire[ 0] == std::byte{ 0xDC} && wire[ 1] == std::byte{ 0x00} && wire[ 2] == std::byte{ 0x10});
         }

         void objects()
         {
            assert( pack::write( node{ node::object{}}) == detail::bytes({ 0x80}));

            node source;
            source[ "a"] = 1L;
            assert( pack::write( source) == detail::bytes({ 0x81, 0xA1, 0x61, 0x01}));
         }

         void timestamps()
         {
            using namespace std::chrono_literals;

            // Timestamp32: seconds fit in 32 bits and nanoseconds are zero
            assert( pack::write( detail::timestamp( 0ms)) == detail::bytes({ 0xD6, 0xFF, 0x00, 0x00, 0x00, 0x00}));
            assert( pack::write( detail::timestamp( 1000ms)) == detail::bytes({ 0xD6, 0xFF, 0x00, 0x00, 0x00, 0x01}));
            assert( pack::write( detail::timestamp( 4294967295000ms)) == detail::bytes({ 0xD6, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}));

            // Timestamp64: nanoseconds are present or seconds need more than 32 bits
            assert( pack::write( detail::timestamp( 1500ms)) == detail::bytes({ 0xD7, 0xFF, 0x77, 0x35, 0x94, 0x00, 0x00, 0x00, 0x00, 0x01}));
            assert( pack::write( detail::timestamp( 4294967296000ms)) == detail::bytes({ 0xD7, 0xFF, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00}));

            // Timestamp96: negative seconds
            assert( pack::write( detail::timestamp( -1500ms)) == detail::bytes({ 0xC7, 0x0C, 0xFF, 0x1D, 0xCD, 0x65, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE}));
         }

         void strictness()
         {
            node source;
            source[ "t"] = core::help::transform::instant( "12:34:56").value();

            // strict: check throws on local_time
            assert( throws( [&]{ pack::check( source); }));

            // gentle: local_time is written as text, A1 74 A8 "12:34:56"
            assert( pack::write( source) == detail::bytes({ 0x81, 0xA1, 0x74, 0xA8, 0x31, 0x32, 0x3A, 0x33, 0x34, 0x3A, 0x35, 0x36}));
         }

         void sources()
         {
            // strings and binaries larger than the internal buffer of non contiguous sources
            node source;
            source[ "text"] = std::string( core::load::pipe::gage * 3, 'x');
            source[ "blob"] = node::binary( core::load::pipe::gage * 2 + 1, std::byte{ 0x2A});

            const auto data = pack::write( source);

            const std::deque< std::byte> deque{ data.begin(), data.end()};
            assert( pack::write( pack::parse( deque)) == data);

            const std::list< std::byte> list{ data.begin(), data.end()};
            assert( pack::write( pack::parse( list)) == data);

            const std::forward_list< std::byte> forward{ data.begin(), data.end()};
            assert( pack::write( pack::parse( forward)) == data);
         }
      } // cases

      void all()
      {
         cases::simples();
         cases::integers();
         cases::decimals();
         cases::strings();
         cases::binaries();
         cases::arrays();
         cases::objects();
         cases::timestamps();
         cases::strictness();
         cases::roundtrip();
         cases::parsing();
         cases::sources();
      }
   } // pack::test

   namespace xml::test
   {
      namespace cases
      {
         namespace detail
         {
            auto roundtrip( const node& node)
            {
               const auto source = compact::write( node);
               const auto target = compact::write( parse( source));
               assert( source == target);
            }

            //! the string value at the path of names in the parsed source
            auto text( const std::string_view source, const auto&... names) -> std::string
            {
               const auto data = parse( source);
               auto item = &data;
               ( ( item = &item->at( names)), ...);
               return item->as_string();
            }
         } // detail

         void writing()
         {
            node source;
            source[ "a"] = "x";
            source[ "b"] = 1;
            source[ "c"] = true;
            source[ "d"] = 2.5;
            source[ "e"] = node::binary{ std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0x03}};
            assert( compact::write( source) == "<a>x</a><b>1</b><c>true</c><d>2.5</d><e>AQID</e>");
            assert( write( source) == "<a>x</a>\n<b>1</b>\n<c>true</c>\n<d>2.5</d>\n<e>AQID</e>");

            node nested;
            nested[ "a"][ "b"][ "c"] = "x";
            assert( compact::write( nested) == "<a><b><c>x</c></b></a>");
            assert( write( nested) == "<a>\n   <b>\n      <c>x</c>\n   </b>\n</a>");

            // a non object root is wrapped in a root element
            assert( compact::write( "x") == "<root>x</root>");
            assert( compact::write( 42) == "<root>42</root>");
         }

         void empty()
         {
            node source;
            source[ "a"] = "";
            source[ "b"] = node::object{};
            assert( compact::write( source) == "<a/><b/>");
            assert( write( source) == "<a/>\n<b/>");

            // empty elements are parsed as empty strings
            assert( detail::text( "<a/>", "a").empty());
            assert( detail::text( "<a></a>", "a").empty());
            assert( detail::text( "<a><b/></a>", "a", "b").empty());
         }

         void nothing()
         {
            node source;
            source[ "a"] = nullptr;
            assert( compact::write( source) == "<a>null</a>");
            assert( write( source) == "<a>null</a>");
            assert( compact::write( nullptr) == "<root>null</root>");
            assert( write( nullptr) == "<root>null</root>");

            // nothing is written as the string null
            assert( detail::text( compact::write( source), "a") == "null");
         }

         void escaping()
         {
            node source;
            source[ "a"] = "<&>\"'\r\n\t";
            assert( compact::write( source) == "<a>&lt;&amp;&gt;\"'&#13;\n\t</a>");

            // control characters other than tab, line feed and carriage return are not allowed in XML 1.0
            assert( throws( []{ compact::write( node{ node::object{ { "a", "a\x01" "b"}}}); }));
         }

         void arrays()
         {
            node scalars;
            scalars[ "a"] = node::array{ "x", "y"};
            assert( compact::write( scalars) == "<a>x y</a>");
            assert( write( scalars) == "<a>\n   x\n   y\n</a>");

            node objects;
            objects[ "a"] = node::array{ node::object{ { "k", "1"}}, node::object{ { "k", "2"}}};
            assert( compact::write( objects) == "<a><k>1</k> <k>2</k></a>");
            assert( write( objects) == "<a>\n   <k>1</k>\n   <k>2</k>\n</a>");
         }

         void parsing()
         {
            assert( detail::text( "<a>x</a>", "a") == "x");
            assert( detail::text( "<a>  x  </a>", "a") == "  x  ");

            const auto nested = parse( "<a><b>x</b><c>y</c></a>");
            assert( nested.at( "a").at( "b").as_string() == "x");
            assert( nested.at( "a").at( "c").as_string() == "y");

            // whitespace between elements is ignored
            assert( detail::text( "<a>\n  <b>1</b>\n</a>", "a", "b") == "1");

            // several top level elements
            const auto many = parse( "<a>x</a><b>y</b>");
            assert( many.at( "a").as_string() == "x");
            assert( many.at( "b").as_string() == "y");

            // repeated elements are kept as duplicated keys
            const auto twice = parse( "<a><b>1</b><b>2</b></a>");
            assert( twice.at( "a").as_object().size() == 2);
            assert( twice.at( "a").as_object().count( "b") == 2);

            // attributes are ignored
            assert( detail::text( "<a b=\"c\">x</a>", "a") == "x");

            // everything is a string
            assert( detail::text( "<a>42</a>", "a") == "42");
            assert( detail::text( "<a>true</a>", "a") == "true");

            assert( parse( "").as_object().empty());
         }

         void unescaping()
         {
            assert( detail::text( "<a>&amp;&lt;&gt;&quot;&apos;</a>", "a") == "&<>\"'");
            assert( detail::text( "<a>&#65;&#x42;</a>", "a") == "AB");
            assert( detail::text( "<a>x\r\ny\rz</a>", "a") == "x\ny\nz");
         }

         void markup()
         {
            assert( detail::text( "<!-- c --><a>x</a>", "a") == "x");
            assert( detail::text( "<a><!-- c --><b>x</b></a>", "a", "b") == "x");
            assert( detail::text( "<!DOCTYPE a><a>x</a>", "a") == "x");
         }

         void prolog()
         {
            assert( detail::text( "<?xml version=\"1.0\" encoding=\"UTF-8\"?><a>x</a>", "a") == "x");
            assert( throws( []{ parse( "<?xml version=\"1.1\"?><a/>"); }));
            assert( throws( []{ parse( "<?xml version=\"1.0\" encoding=\"latin1\"?><a/>"); }));
         }

         void malformed()
         {
            assert( throws( []{ parse( "<a>x</b>"); }));
            assert( throws( []{ parse( "<a>x<b>y</b></a>"); }));
            assert( throws( []{ parse( "<a><![CDATA[x]]></a>"); }));
            assert( throws( []{ parse( "<a>&foo;</a>"); }));
            assert( throws( []{ parse( "<a>&#1;</a>"); }));
            assert( throws( []{ parse( "<a>\x01</a>"); }));
            assert( throws( []{ parse( "<a>x"); }));
            assert( throws( []{ parse( "x"); }));
         }

         void strictness()
         {
            node source;
            source[ "a"] = "x";
            source[ "b"][ "c"] = "y";
            source[ "d"] = nullptr;
            assert( &check( source) == &source);

            // duplicated keys are allowed
            check( node{ node::object{ { "a", "1"}, { "a", "2"}}});
            check( node{ node::object{ { "_a-b.c:d", "x"}}});

            assert( throws( []{ check( "x"); }));
            assert( throws( []{ check( node{ node::object{ { "a", node::array{ "x"}}}}); }));
            assert( throws( []{ check( node{ node::object{ { "", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "1a", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a b", "x"}}}); }));
         }

         void roundtrip()
         {
            node source;
            source[ "a"] = "x";
            source[ "b"] = "a <&> \"b\"\r\nc\td";
            source[ "c"][ "d"] = "y";
            source[ "c"][ "e"] = "";
            source[ "f"] = node::object{ { "g", "1"}, { "g", "2"}};
            detail::roundtrip( source);

            // the elegant form parses back to the same data
            assert( compact::write( parse( write( source))) == compact::write( source));
         }
      } // cases

      void all()
      {
         cases::writing();
         cases::empty();
         cases::nothing();
         cases::escaping();
         cases::arrays();
         cases::parsing();
         cases::unescaping();
         cases::markup();
         cases::prolog();
         cases::malformed();
         cases::strictness();
         cases::roundtrip();
      }
   } // xml::test

   namespace ini::test
   {
      namespace cases
      {
         namespace detail
         {
            //! the tree read back from what was written is the same tree
            auto roundtrip( const node& node)
            {
               assert( json::compact::write( parse( write( node))) == json::compact::write( node));
            }

            //! the parsed source as compact json
            auto shape( const std::string_view source) -> std::string
            {
               return json::compact::write( parse( source));
            }
         } // detail

         void writing()
         {
            node flat;
            flat[ "name"] = "polylite";
            flat[ "version"] = 6;
            flat[ "ratio"] = 0.5;
            flat[ "debug"] = true;
            flat[ "none"] = nullptr;
            assert( write( flat) == "name = polylite\nversion = 6\nratio = 0.5\ndebug = true\nnone = null\n\n");

            node sections;
            sections[ "title"] = "demo";
            sections[ "server"][ "host"] = "localhost";
            sections[ "server"][ "port"] = 8080;
            sections[ "client"][ "retry"] = 3;
            assert( write( sections) == "title = demo\n\n[server]\nhost = localhost\nport = 8080\n\n[client]\nretry = 3\n\n");

            node nested;
            nested[ "a"][ "b"][ "c"] = "x";
            assert( write( nested) == "[a.b]\nc = x\n\n");

            node empty;
            empty[ "obj"] = node::object{};
            assert( write( empty) == "[obj]\n\n");

            node blob;
            blob[ "a"] = node::binary{ std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0x03}};
            assert( write( blob) == "a = AQID\n\n");
         }

         void strings()
         {
            node source;
            source[ "path"] = "C:\\dir";
            source[ "quote"] = "say \"hi\"";
            source[ "lines"] = "one\ntwo";
            source[ "tab"] = "a\tb";
            source[ "back"] = "a\bb";
            source[ "lead"] = " x";
            source[ "tail"] = "x ";
            source[ "comment"] = "a ; b # c";
            source[ "raw"] = "a\rb";
            source[ "equal"] = "a=b";
            source[ "empty"] = "";
            assert( write( source) ==
               "path = C:\\\\dir\n"
               "quote = say \\\"hi\\\"\n"
               "lines = one\\ntwo\n"
               "tab = a\\tb\n"
               "back = a\\bb\n"
               "lead = \" x\"\n"
               "tail = \"x \"\n"
               "comment = \"a ; b # c\"\n"
               "raw = \"a\rb\"\n"
               "equal = a=b\n"
               "empty = \n\n");

            detail::roundtrip( source);
         }

         void arrays()
         {
            node scalars;
            scalars[ "list"] = node::array{ "x", "y"};
            assert( write( scalars) == "list[] = x\nlist[] = y\n\n");

            node grid;
            grid[ "grid"] = node::array{ node::array{ "1", "2"}, node::array{ "3"}};
            assert( write( grid) == "[grid[]]\n[] = 1\n[] = 2\n\n[grid[]]\n[] = 3\n\n");

            // arrays of arrays without objects are written as one section per inner array
            const auto grids = [] ( const std::string_view json, const std::string_view ini)
            {
               const auto data = json::parse( json);
               assert( write( data) == ini);
               detail::roundtrip( data);
            };

            grids( R"({"g":[["1"],[]]})", "[g[]]\n[] = 1\n\n[g[]]\n[]\n\n");
            grids( R"({"g":[[["1","2"],["3"]]]})", "[g[]]\n[0][] = 1\n[0][] = 2\n[1][] = 3\n\n");
            grids( R"({"s":{"k":"v","g":[["1"]]}})", "[s]\nk = v\n\n[s.g[]]\n[] = 1\n\n");
            grids( R"({"a":[{"g":[["1"]]},{"g":[["2"]]}]})", "[a[0].g[]]\n[] = 1\n\n[a[1].g[]]\n[] = 2\n\n");
            grids( R"([["1","2"],["3"]])", "[[]]\n[] = 1\n[] = 2\n\n[[]]\n[] = 3\n\n");
            grids( R"([[],[]])", "[[]]\n[]\n\n[[]]\n[]\n\n");

            // otherwise the line form is used
            grids( R"({"a":["x",[["1"]]]})", "a[0] = x\na[1][0][] = 1\n\n");
            grids( R"({"a":[[{"k":"v"}],["1"]]})", "a[0][0].k = v\na[1][0] = 1\n\n");

            // an element written as sections before one written as lines makes the whole array lines, to keep the order
            grids( R"({"a":[{"k":"v"},"x"]})", "a[0].k = v\na[1] = x\n\n");
            grids( R"({"a":[{"k":"v"},[]]})", "a[0].k = v\na[1][]\n\n");
            grids( R"({"a":[{"b":{"c":"1"},"l":[{"m":"2"}]},"x"]})", "a[0].b.c = 1\na[0].l[0].m = 2\na[1] = x\n\n");
            grids( R"([{"k":"v"},"x"])", "[0].k = v\n[1] = x\n\n");

            // an empty object written as lines is its path alone
            grids( R"({"a":[{},"x"]})", "a[0]\na[1] = x\n\n");
            grids( R"({"a":[{"k":{}},"x"]})", "a[0].k\na[1] = x\n\n");
            grids( R"({"s":{"a":[{},[]]}})", "[s]\na[0]\na[1][]\n\n");
            grids( R"([{},"y"])", "[0]\n[1] = y\n\n");
            grids( R"([[{}],["x"],"y"])", "[0][0]\n[1][0] = x\n[2] = y\n\n");

            // an empty object in sections is written by index, since an empty [a[]] is an empty array
            grids( R"({"a":[{}]})", "[a[0]]\n\n");
            grids( R"({"a":[{},{"k":"v"}]})", "[a[0]]\n\n[a[1]]\nk = v\n\n");

            node mixed;
            mixed[ "mixed"] = node::array{ "x", node::object{ { "k", "v"}}};
            assert( write( mixed) == "mixed[0] = x\n\n[mixed[1]]\nk = v\n\n");

            node objects;
            objects[ "user"] = node::array{ node::object{ { "name", "ann"}}, node::object{ { "name", "bob"}}};
            assert( write( objects) == "[user[]]\nname = ann\n\n[user[]]\nname = bob\n\n");

            node tree;
            tree[ "tree"] = node::array{ node::object{ { "leaf", node::object{ { "x", "1"}}}}, node::object{ { "y", "2"}}};
            assert( write( tree) == "[tree[0].leaf]\nx = 1\n\n[tree[1]]\ny = 2\n\n");

            node empty;
            empty[ "arr"] = node::array{};
            empty[ "s"][ "e"] = node::array{};
            assert( write( empty) == "arr[]\n\n[s]\ne[]\n\n");

            detail::roundtrip( scalars);
            detail::roundtrip( grid);
            detail::roundtrip( mixed);
            detail::roundtrip( objects);
            detail::roundtrip( tree);
            detail::roundtrip( empty);
         }

         void roots()
         {
            assert( write( node::array{ "a", "b"}) == "[] = a\n[] = b\n\n");
            assert( write( node::array{ node::object{ { "k", "1"}}, node::object{ { "k", "2"}}}) == "[[]]\nk = 1\n\n[[]]\nk = 2\n\n");
            assert( write( node::array{ "a", node::object{ { "k", "1"}}}) == "[0] = a\n\n[[1]]\nk = 1\n\n");
            assert( write( node::array{ node::object{ { "a", node::object{ { "x", "1"}}}}, node::object{ { "k", "2"}}}) == "[[0].a]\nx = 1\n\n[[1]]\nk = 2\n\n");
            assert( write( node::array{}) == "[]\n\n");
            assert( write( node::array{ "a", node::array{}}) == "[0] = a\n[1][]\n\n");

            // a root value is written with an empty path
            assert( write( "hello = world") == "= hello = world\n\n");
            assert( write( "") == "= \n\n");
            assert( write( " x") == "= \" x\"\n\n");
            assert( write( 42) == "= 42\n\n");
            assert( write( nullptr) == "= null\n\n");
            assert( write( node::object{}).empty());
            detail::roundtrip( node::object{});

            // nothing is written as null and parsed back as the string null
            assert( detail::shape( write( nullptr)) == R"("null")");
            assert( detail::shape( write( node::object{ { "a", nullptr}})) == R"({"a":"null"})");

            detail::roundtrip( node::array{ "a", "b"});
            detail::roundtrip( node::array{ node::object{ { "k", "1"}}, node::object{ { "k", "2"}}});
            detail::roundtrip( node::array{ "a", node::object{ { "k", "1"}}});
            detail::roundtrip( node::array{ "a", "b", node::array{ node::object{ { "k", "1"}}, node::object{ { "k", "2"}}}});
            detail::roundtrip( node::array{});
            detail::roundtrip( node::array{ "a", node::array{}});
            detail::roundtrip( node::array{ node::object{}, node::object{}});
            detail::roundtrip( "hello = world");
            detail::roundtrip( "");
            detail::roundtrip( " x");
            detail::roundtrip( "[x]");
            detail::roundtrip( ";x");
         }

         void parsing()
         {
            assert( detail::shape( "a = x\nb = y\n") == R"({"a":"x","b":"y"})");
            assert( detail::shape( "a=x") == R"({"a":"x"})");
            assert( detail::shape( "a = x\r\nb = y\r\n") == R"({"a":"x","b":"y"})");

            // everything is a string
            assert( detail::shape( "a = 42\nb = true\nc = null\nd = 2026-12-02\n") == R"({"a":"42","b":"true","c":"null","d":"2026-12-02"})");

            // an empty value is an empty string
            assert( detail::shape( "a =\nb = \n") == R"({"a":"","b":""})");

            // sections and dotted keys
            assert( detail::shape( "top = 1\n[s]\nk = 2\n[t.u]\nk = 3\n") == R"({"top":"1","s":{"k":"2"},"t":{"u":{"k":"3"}}})");
            assert( detail::shape( "[a]\nb.c = 1\n") == R"({"a":{"b":{"c":"1"}}})");

            // whitespace around names and indexes is not part of them
            assert( detail::shape( "[ a . b ]\n c . d = 1\n") == R"({"a":{"b":{"c":{"d":"1"}}}})");
            assert( detail::shape( "k [ 0 ] . x = 1\nk [ ] = 2\n") == R"({"k":[{"x":"1"},"2"]})");
            assert( detail::shape( "[ ]\n") == "[]");
            assert( detail::shape( "[a]\nb [ ]\n") == R"({"a":{"b":[]}})");
            assert( detail::shape( "[a[ ]]\nk = 1\n") == R"({"a":[{"k":"1"}]})");

            // a section that ends with [] only appends once something is added to it
            assert( detail::shape( "[a.b[]]\n[a.c]\n") == R"({"a":{"b":[],"c":{}}})");
            assert( detail::shape( "[a.b[]]\nd = 42\n") == R"({"a":{"b":[{"d":"42"}]}})");
            assert( detail::shape( "[a[]]\nk\n") == R"({"a":[{"k":{}}]})");
            assert( detail::shape( "[[]]\n") == "[]");
            assert( detail::shape( "[a]\nx = 1\n[b]\ny = 2\n[a]\nz = 3\n") == R"({"a":{"x":"1","z":"3"},"b":{"y":"2"}})");

            // arrays
            assert( detail::shape( "k[] = a\nk[] = b\n") == R"({"k":["a","b"]})");
            assert( throws( []{ parse( "k[1] = b\nk[0] = a\n"); }));
            assert( detail::shape( "k[] = a\nk[] = b\nk[2] = c\n") == R"({"k":["a","b","c"]})");
            assert( throws( []{ parse( "k[] = a\nk[] = b\nk[3] = c\n"); }));
            assert( throws( []{ parse( "k[4000000000] = c\n"); }));
            assert( detail::shape( "k[0][] = a\nk[0][] = b\nk[1][] = c\n") == R"({"k":[["a","b"],["c"]]})");
            assert( detail::shape( "[a[]]\nk = 1\n[a[]]\nk = 2\n") == R"({"a":[{"k":"1"},{"k":"2"}]})");
            assert( detail::shape( "[a[0].b]\nk = 1\n[a[0].c]\nk = 2\n") == R"({"a":[{"b":{"k":"1"},"c":{"k":"2"}}]})");

            // empty arrays
            assert( detail::shape( "k[]\n") == R"({"k":[]})");
            assert( detail::shape( "k[] ; c\n") == R"({"k":[]})");
            assert( detail::shape( "k[]\nk[] = 42\n") == R"({"k":["42"]})");
            assert( detail::shape( "k[] = 42\nk[]\n") == R"({"k":["42"]})");
            assert( detail::shape( "[s]\nk[]\n") == R"({"s":{"k":[]}})");

            // root arrays
            assert( detail::shape( "[] = a\n[] = b\n") == R"(["a","b"])");
            assert( detail::shape( "[[0]]\nk = 1\n[[1]]\nk = 2\n") == R"([{"k":"1"},{"k":"2"}])");
            assert( detail::shape( "[[]]\nk = 1\n[[]]\nk = 2\n") == R"([{"k":"1"},{"k":"2"}])");
            assert( detail::shape( "[0] = a\n[[1]]\nk = 1\n") == R"(["a",{"k":"1"}])");
            assert( detail::shape( "[[0].a]\nx = 1\n") == R"([{"a":{"x":"1"}}])");

            // a path without = is an empty object, without starting a section
            assert( detail::shape( "[0]\n") == R"([{}])");
            assert( detail::shape( "[0]\n[1] = y\n") == R"([{},"y"])");
            assert( detail::shape( "[0].k\n") == R"([{"k":{}}])");
            assert( detail::shape( "[0][] ; c\n") == R"([[]])");
            assert( detail::shape( "a\n") == R"({"a":{}})");
            assert( detail::shape( "a[0]\na[1] = x\n") == R"({"a":[{},"x"]})");
            assert( detail::shape( "a[0].k\na[1] = x\n") == R"({"a":[{"k":{}},"x"]})");
            assert( detail::shape( "[s]\nb ; k = v\nc = 1\n") == R"({"s":{"b":{},"c":"1"}})");
            assert( detail::shape( "a.k = 1\na\n") == R"({"a":{"k":"1"}})");

            // only digits up to the first ] is a path, and anything else a section
            assert( detail::shape( "[1a]\nk = 1\n") == R"({"1a":{"k":"1"}})");
            assert( detail::shape( "[ 0 ]\n") == R"([{}])");

            // a sole [] is an empty array
            assert( detail::shape( "[]\n") == "[]");
            assert( detail::shape( "[] ; c\n") == "[]");
            assert( detail::shape( "[0] = a\n[1][]\n") == R"(["a",[]])");
            assert( detail::shape( "[grid[]]\n[]\n") == R"({"grid":[[]]})");

            // an empty path is the root value
            assert( detail::shape( "= foo\n") == R"("foo")");
            assert( detail::shape( "; c\n= \"a = b\"\n# c\n\n") == R"("a = b")");
            assert( detail::shape( "=foo = bar\n") == R"("foo = bar")");

            // nothing at all is an empty object
            assert( detail::shape( "") == "{}");
            assert( detail::shape( "; c\n\n# c\n") == "{}");
         }

         void overwriting()
         {
            assert( detail::shape( "a = x\n[a]\nk = 1\n") == R"({"a":{"k":"1"}})");
            assert( detail::shape( "[a]\nk = 1\n[[0]]\na = x\n") == R"([{"a":"x"}])");
            assert( detail::shape( "a = x\na[] = y\n") == R"({"a":["y"]})");
            assert( detail::shape( "a = x\na[]\n") == R"({"a":[]})");

            // a repeated key keeps every value, as in git-config
            assert( detail::shape( "a = x\na = y\n") == R"({"a":"x","a":"y"})");
            assert( detail::shape( "a.b = x\na = y\n") == R"({"a":{"b":"x"},"a":"y"})");
            assert( detail::shape( "[s]\nk = 1\n[s]\nk = 2\n") == R"({"s":{"k":"1","k":"2"}})");
            detail::roundtrip( node::object{ { "k", "1"}, { "k", "2"}});

            // a root value replaces everything before it and is replaced by what follows
            assert( detail::shape( "a = 1\n= foo\n") == R"("foo")");
            assert( detail::shape( "= foo\na = 1\n") == R"({"a":"1"})");
            assert( detail::shape( "= foo\n[s]\n") == R"({"s":{}})");
            assert( detail::shape( "= foo\n= bar\n") == R"("bar")");

            // within a section, an empty path is the section itself
            assert( detail::shape( "[s]\nk = 1\n= foo\n") == R"({"s":"foo"})");
            assert( detail::shape( "[s]\nk = 1\n= foo\nk = 2\n") == R"({"s":{"k":"2"}})");
         }

         void comments()
         {
            assert( detail::shape( "; c\n# c\n  ; c\na = x\n") == R"({"a":"x"})");
            assert( detail::shape( "a = x ; c\nb = y # c\n") == R"({"a":"x","b":"y"})");
            assert( detail::shape( "[s] ; c\nk = 1\n") == R"({"s":{"k":"1"}})");
            assert( detail::shape( "[s] ; k = v\n") == R"({"s":{}})");
            assert( detail::shape( "k[] ; k = v\n") == R"({"k":[]})");
            assert( detail::shape( "= foo ; k = v\n") == R"("foo")");
            assert( detail::shape( "a = \"x ; # y\" ; c\n") == R"({"a":"x ; # y"})");
         }

         void values()
         {
            // whitespace at the ends is trimmed and other whitespace is kept
            assert( detail::shape( "a =   x \t y   \n") == R"({"a":"x \t y"})");

            // quotes keep whitespace and may cover parts of the value
            assert( detail::shape( "a = \" x \"\n") == R"({"a":" x "})");
            assert( detail::shape( "a = x\" y \"z\n") == R"({"a":"x y z"})");

            // escapes apply everywhere
            assert( detail::shape( R"(a = x\ny\tz\b\\\")" "\n") == R"({"a":"x\ny\tz\b\\\""})");
            assert( detail::shape( R"(a = "x\ny")" "\n") == R"({"a":"x\ny"})");

            // a backslash at the end of a line continues the value on the next line
            assert( detail::shape( "a = foo \\\n   bar\n") == R"({"a":"foo    bar"})");

            // = in a value is kept
            assert( detail::shape( "a = b=c\n") == R"({"a":"b=c"})");
         }

         void malformed()
         {
            assert( throws( []{ parse( "[a\n"); }));
            assert( throws( []{ parse( "a[0 = 1\n"); }));
            assert( throws( []{ parse( "a[x] = 1\n"); }));
            assert( throws( []{ parse( "a[0]b = 1\n"); }));
            assert( throws( []{ parse( "a = C:\\dir\n"); }));
            assert( throws( []{ parse( "a = \"open\n"); }));
            assert( throws( []{ parse( "[\n"); }));
            assert( throws( []{ parse( "a[1]\n"); }));
         }

         void strictness()
         {
            node source;
            source[ "a"] = "x";
            source[ "b"][ "c"] = node::array{ "y"};
            source[ "_a-b:c"] = "z";
            assert( &check( source) == &source);

            assert( throws( []{ check( node{ node::object{ { "", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { " a", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a ", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { ";a", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "#a", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a;b", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a#b", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "1", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a.b", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a[b", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a]b", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a=b", "x"}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a\nb", "x"}}}); }));

            // repeated keys are allowed for trivial values, as in git-config
            check( node{ node::object{ { "a", "1"}, { "a", "2"}}});

            // but not for objects and arrays, since repeated sections are merged
            assert( throws( []{ check( node{ node::object{ { "a", node::object{ { "x", "1"}}}, { "a", node::object{ { "y", "2"}}}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a", node::array{ "1"}}, { "a", node::array{ "2"}}}}); }));
            assert( throws( []{ check( node{ node::object{ { "a", "1"}, { "a", node::object{}}}}); }));
         }
      } // cases

      void all()
      {
         cases::writing();
         cases::strings();
         cases::arrays();
         cases::roots();
         cases::parsing();
         cases::overwriting();
         cases::comments();
         cases::values();
         cases::malformed();
         cases::strictness();
      }
   } // ini::test

   namespace xml::plist::test
   {
      namespace cases
      {
         namespace detail
         {
            auto roundtrip( const node& node)
            {
               const auto source = compact::write( node);
               const auto target = compact::write( parse( source));
               assert( source == target);
            }
         } // detail

         void writing()
         {
            assert( compact::write( true) == "<true/>");
            assert( compact::write( false) == "<false/>");
            assert( compact::write( -42) == "<integer>-42</integer>");
            assert( compact::write( 3.25) == "<real>3.25</real>");
            assert( compact::write( "qwerty") == "<string>qwerty</string>");
            assert( compact::write( node{ node::binary{ std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0xFF}}}) == "<data>AQL/</data>");

            assert( compact::write( node{ node::object{}}) == "<dict/>");
            assert( compact::write( node{ node::array{}}) == "<array/>");

            node source;
            source[ "a"] = 1;
            source[ "b"][ 0] = true;
            assert( compact::write( source) == "<dict><key>a</key><integer>1</integer><key>b</key><array><true/></array></dict>");
            assert( write( source) == "<dict>\n   <key>a</key>\n   <integer>1</integer>\n   <key>b</key>\n   <array>\n      <true/>\n   </array>\n</dict>");
         }

         void escaping()
         {
            assert( compact::write( "a <&> \"b\" 'c'") == "<string>a &lt;&amp;&gt; \"b\" 'c'</string>");
            assert( compact::write( "a\r\nb\tc") == "<string>a&#13;\nb\tc</string>");

            node source;
            source[ "<&>"] = 1;
            assert( compact::write( source) == "<dict><key>&lt;&amp;&gt;</key><integer>1</integer></dict>");

            // control characters other than tab, line feed and carriage return are not allowed in XML 1.0
            assert( throws( []{ compact::write( "a\x01" "b"); }));
            assert( compact::write( "a\x7F" "b") == "<string>a\x7F" "b</string>");
         }

         void instants()
         {
            using namespace std::chrono;

            // zoned times are written as UTC with whole seconds
            #if defined( __cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
            const auto zoned = node::zoned_datetime{ "Europe/Stockholm", local_days{ 2026y/11/6} + 10h + 28min + 34s + 999ms};
            #else
            const auto zoned = node::zoned_datetime{ sys_days{ 2026y/11/6} + 9h + 28min + 34s + 999ms};
            #endif
            assert( compact::write( zoned) == "<date>2026-11-06T09:28:34Z</date>");

            const auto parsed = plist::parse( "<date>2026-11-06T09:28:34Z</date>");
            #if defined( __cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
            assert( parsed.as_zoned_datetime().get_sys_time() == sys_days{ 2026y/11/6} + 9h + 28min + 34s);
            #else
            assert( parsed.as_zoned_datetime() == sys_days{ 2026y/11/6} + 9h + 28min + 34s);
            #endif

            // plist dates must be UTC
            assert( throws( []{ plist::parse( "<date>2026-11-06T09:28:34</date>"); }));
            assert( throws( []{ plist::parse( "<date>2026-11-06</date>"); }));
         }

         void strictness()
         {
            // strict: check throws on nothing and local instants
            assert( throws( []{ check( nullptr); }));
            assert( throws( []{ check( core::help::transform::instant( "2026-11-05").value()); }));
            assert( throws( []{ check( core::help::transform::instant( "12:34:56").value()); }));
            assert( throws( []{ check( core::help::transform::instant( "2026-11-05T12:34:56").value()); }));

            // gentle: written as strings
            assert( compact::write( nullptr) == "<string>null</string>");
            assert( compact::write( core::help::transform::instant( "2026-11-05").value()) == "<string>2026-11-05</string>");
            assert( compact::write( core::help::transform::instant( "12:34:56").value()) == "<string>12:34:56</string>");
         }

         void whole()
         {
            constexpr std::string_view head =
               "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
               "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
               "<plist version=\"1.0\">\n";

            assert( plist::whole( 42) == std::format( "{}<integer>42</integer>\n</plist>", head));
            assert( compact::whole( 42).ends_with( "<plist version=\"1.0\"><integer>42</integer></plist>"));

            // both forms parse back
            assert( plist::parse( plist::whole( 42)).as_integer() == 42);
            assert( plist::parse( compact::whole( 42)).as_integer() == 42);
         }

         void parsing()
         {
            assert( plist::parse( "<true/>").as_boolean() == true);
            assert( plist::parse( "<false/>").as_boolean() == false);
            assert( plist::parse( "<true></true>").as_boolean() == true);
            assert( plist::parse( "<integer>-42</integer>").as_integer() == -42);
            assert( plist::parse( "<integer>+7</integer>").as_integer() == 7);
            assert( plist::parse( "<integer>0x1F</integer>").as_integer() == 31);
            assert( plist::parse( "<real>3.25</real>").as_decimal() == 3.25);
            assert( plist::parse( "<real>42</real>").as_decimal() == 42.0);
            assert( plist::parse( "<real>+infinity</real>").as_decimal() == std::numeric_limits< node::decimal>::infinity());
            assert( plist::parse( "<real>-inf</real>").as_decimal() == -std::numeric_limits< node::decimal>::infinity());
            assert( std::isnan( plist::parse( "<real>nan</real>").as_decimal()));
            assert( plist::parse( "<string>qwerty</string>").as_string() == "qwerty");
            assert( plist::parse( "<string/>").as_string().empty());
            assert( plist::parse( "<string></string>").as_string().empty());
            assert( plist::parse( "<data>AQL/</data>").as_binary() == node::binary( { std::byte{ 0x01}, std::byte{ 0x02}, std::byte{ 0xFF}}));

            assert( plist::parse( "<dict/>").as_object().empty());
            assert( plist::parse( "<array/>").as_array().empty());

            const auto parsed = plist::parse( "<dict><key>a</key><integer>1</integer><key>b</key><array><true/><string>x</string></array></dict>");
            assert( parsed.at( "a").as_integer() == 1);
            assert( parsed.at( "b").at( 0).as_boolean() == true);
            assert( parsed.at( "b").at( 1).as_string() == "x");
         }

         void unescaping()
         {
            assert( plist::parse( "<string>&amp;&lt;&gt;&quot;&apos;</string>").as_string() == "&<>\"'");
            assert( plist::parse( "<string>&#65;&#x42;&#x1F600;</string>").as_string() == "AB\xF0\x9F\x98\x80");

            // literal line breaks are normalized, a character reference keeps the carriage return
            assert( plist::parse( "<string>a\r\nb\rc\nd</string>").as_string() == "a\nb\nc\nd");
            assert( plist::parse( "<string>a&#13;\nb\tc</string>").as_string() == "a\r\nb\tc");

            const auto escaped = plist::parse( "<dict><key>&lt;&amp;&gt;</key><true/></dict>");
            assert( escaped.at( "<&>").as_boolean() == true);

            assert( throws( []{ plist::parse( "<string>&foo;</string>"); }));
            assert( throws( []{ plist::parse( "<string>&#0;</string>"); }));
            assert( throws( []{ plist::parse( "<string>&#xD800;</string>"); }));
            assert( throws( []{ plist::parse( "<string>&#X41;</string>"); }));
            assert( throws( []{ plist::parse( "<string>a\x01" "b</string>"); }));
         }

         void markup()
         {
            // declaration, doctype, comments and whitespace around the plist element
            const auto parsed = plist::parse(
               "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
               "<!-- c -->\n"
               "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
               "<!-- a > b -->\n"
               "<plist version=\"1.0\">\n"
               "   <!-- c -->\n"
               "   <dict >\n"
               "      <!-- c -->\n"
               "      <key>a</key>\n"
               "      <!-- c -->\n"
               "      <integer>1</integer>\n"
               "      <key>b</key>\n"
               "      <true />\n"
               "   </dict >\n"
               "</plist>\n"
               "<!-- c -->\n");
            assert( parsed.at( "a").as_integer() == 1);
            assert( parsed.at( "b").as_boolean() == true);
         }

         void prolog()
         {
            // the declaration is optional and so are its version and encoding
            assert( plist::parse( "<?xml version=\"1.0\" encoding=\"UTF-8\"?><true/>").as_boolean());
            assert( plist::parse( "<?xml version=\"1.0\"?><true/>").as_boolean());
            assert( plist::parse( "<?xml encoding=\"UTF-8\"?><true/>").as_boolean());
            assert( plist::parse( "<?xml version='1.0' encoding='UTF-8'?><true/>").as_boolean());

            // encoding names are case-insensitive
            assert( plist::parse( "<?xml version=\"1.0\" encoding=\"utf-8\"?><true/>").as_boolean());

            // only XML 1.0 in UTF-8 is supported
            assert( throws( []{ plist::parse( "<?xml version=\"1.1\"?><true/>"); }));
            assert( throws( []{ plist::parse( "<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><true/>"); }));
            assert( throws( []{ plist::parse( "<?xml version=\"1.0\" encoding=\"UTF8\"?><true/>"); }));

            // the plist version is optional, but only 1.0 is supported
            assert( plist::parse( "<plist><true/></plist>").as_boolean());
            assert( plist::parse( "<plist version=\"1.0\"><true/></plist>").as_boolean());
            assert( throws( []{ plist::parse( "<plist version=\"2.0\"><true/></plist>"); }));

            // comments and processing instructions may precede the doctype and the root without a declaration
            assert( plist::parse( "<!-- c --><true/>").as_boolean());
            assert( plist::parse( "<?pi x?><true/>").as_boolean());
            assert( plist::parse( "<!-- c --><!DOCTYPE plist><true/>").as_boolean());

            // processing instructions are ignored everywhere
            const auto parsed = plist::parse(
               "<?xml version=\"1.0\"?>"
               "<?pi x?>"
               "<!DOCTYPE plist>"
               "<?pi x?>"
               "<plist>"
               "<?pi x?>"
               "<dict><?pi x?><key>a</key><?pi x?><array><?pi x?><true/><?pi x?></array></dict>"
               "<?pi x?>"
               "</plist>"
               "<?pi x?>");
            assert( parsed.at( "a").at( 0).as_boolean());
         }

         void malformed()
         {
            // a value where a key is expected
            assert( throws( []{ plist::parse( "<dict><string>x</string></dict>"); }));
            // mismatched closing tag
            assert( throws( []{ plist::parse( "<array><string>x</integer></array>"); }));
            assert( throws( []{ plist::parse( "<plist><true/></dict>"); }));
            // unknown element
            assert( throws( []{ plist::parse( "<foo/>"); }));
            // the plist element must contain a value
            assert( throws( []{ plist::parse( "<plist/>"); }));
            assert( throws( []{ plist::parse( "<plist></plist>"); }));
            // invalid values
            assert( throws( []{ plist::parse( "<integer>1.5</integer>"); }));
            assert( throws( []{ plist::parse( "<integer>x</integer>"); }));
            assert( throws( []{ plist::parse( "<real>x</real>"); }));
            // unterminated input
            assert( throws( []{ plist::parse( "<array><true/>"); }));
            assert( throws( []{ plist::parse( "<!-- c"); }));
            // trailing data
            assert( throws( []{ plist::parse( "<true/><true/>"); }));
            assert( throws( []{ plist::parse( "<true/>junk"); }));
            // CDATA sections are not supported yet
            assert( throws( []{ plist::parse( "<string><![CDATA[x]]></string>"); }));
         }

         void roundtrip()
         {
            using namespace std::chrono;

            detail::roundtrip( true);
            detail::roundtrip( false);
            detail::roundtrip( 42);
            detail::roundtrip( std::numeric_limits< node::integer>::min());
            detail::roundtrip( std::numeric_limits< node::integer>::max());
            detail::roundtrip( 3.14);
            detail::roundtrip( std::numeric_limits< node::decimal>::infinity());
            detail::roundtrip( "a <&> \"b\"\r\nc\td");
            detail::roundtrip( node{ node::binary( 256)});
            detail::roundtrip( node{ node::zoned_datetime{ sys_seconds{ sys_days{ 2026y/11/5} + 21h + 54min + 20s}}});

            node source;
            source[ "aaa"] = true;
            source[ "bbb"] = -42;
            source[ "ccc"] = 3.14;
            source[ "ddd"] = "qwerty";
            source[ "eee"][ 0] = 123456;
            source[ "eee"][ 1] = node::object{};
            source[ "eee"][ 2] = node::array{};
            source[ "fff"][ "xxx"] = 123;
            source[ "fff"][ "yyy"] = 456;
            detail::roundtrip( source);

            // the elegant and whole forms parse back to the same data
            assert( compact::write( plist::parse( write( source))) == compact::write( source));
            assert( compact::write( plist::parse( plist::whole( source))) == compact::write( source));
         }
      } // cases

      void all()
      {
         cases::writing();
         cases::escaping();
         cases::instants();
         cases::strictness();
         cases::whole();
         cases::parsing();
         cases::unescaping();
         cases::markup();
         cases::prolog();
         cases::malformed();
         cases::roundtrip();
      }
   } // xml::plist::test

   namespace streams::test
   {
      namespace cases
      {
         node sample()
         {
            node root;
            root[ "name"] = std::string{ "polylite"};
            root[ "answer"] = node::integer{ 42};
            root[ "ratio"] = node::decimal{ 3.5};
            root[ "tags"] = node::array{ std::string{ "x"}, std::string{ "y"}};
            return root;
         }

         void json_streams()
         {
            const auto root = sample();
            const auto text = json::write( root);

            std::ostringstream out;
            json::write( root, out);
            assert( out.str() == text);

            std::istringstream in{ text};
            const auto back = json::parse( in);
            assert( json::write( back) == text);
         }

         void yaml_streams()
         {
            const auto root = sample();
            const auto text = yaml::write( root);

            std::ostringstream out;
            yaml::write( root, out);
            assert( out.str() == text);

            std::istringstream in{ text};
            const auto back = yaml::parse( in);
            assert( yaml::write( back) == text);
         }

         void toml_streams()
         {
            const auto root = sample();
            const auto text = toml::write( root);

            std::ostringstream out;
            toml::write( root, out);
            assert( out.str() == text);

            std::istringstream in{ text};
            const auto back = toml::parse( in);
            assert( toml::write( back) == text);
         }

         void cbor_streams()
         {
            const auto root = sample();
            const auto bytes = cbor::write( root);

            std::ostringstream out;
            cbor::write( root, out);
            const auto produced = out.str();
            assert( produced.size() == bytes.size());
            assert( std::equal( bytes.begin(), bytes.end(), produced.begin(),
               []( std::byte a, char b) { return a == static_cast< std::byte>( b); }));

            std::istringstream in{ produced};
            const auto back = cbor::parse( in);
            assert( cbor::write( back) == bytes);
         }

         void pack_streams()
         {
            const auto root = sample();
            const auto bytes = pack::write( root);

            std::ostringstream out;
            pack::write( root, out);
            const auto produced = out.str();
            assert( produced.size() == bytes.size());
            assert( std::equal( bytes.begin(), bytes.end(), produced.begin(),
               []( std::byte a, char b) { return a == static_cast< std::byte>( b); }));

            std::istringstream in{ produced};
            const auto back = pack::parse( in);
            assert( pack::write( back) == bytes);
         }
      } // cases

      void all()
      {
         cases::json_streams();
         cases::yaml_streams();
         cases::toml_streams();
         cases::cbor_streams();
         cases::pack_streams();
      }
   } // streams::test
} // poly_version


int main( const int argc, const char* const argv[])
{
   try
   {
      if( argc > 1)
      {
         for( int idx = 1; idx < argc; ++idx)
         {
            const std::string_view path{ argv[ idx]};
            std::ifstream file{ argv[ idx]};
            if( ! file)
               throw std::runtime_error{ std::format( "failed to open file [{}]", argv[ idx])};

            if(      path.ends_with( ".json")) poly::json::parse( file);
            else if( path.ends_with( ".toml")) poly::toml::parse( file);
            else if( path.ends_with( ".yaml")
                  || path.ends_with( ".yml"))  poly::yaml::parse( file);
            else throw std::runtime_error{ std::format( "unknown extension for file [{}] (expected .json, .toml, .yaml, .yml)", argv[ idx])};
         }
      }
      else
      {
         poly::core::help::test::all();
         poly::base::test::all();
         poly::tool::test::all();
         poly::json::test::all();
         poly::toml::test::all();
         poly::yaml::test::all();
         poly::cbor::test::all();
         poly::pack::test::all();
         poly::xml::test::all();
         poly::ini::test::all();
         poly::xml::plist::test::all();
         poly::streams::test::all();
      }

      return 0;
   }
   catch( const std::exception& e)
   {
      std::println( stderr, "{}", e.what());
      return 1;
   }
}
