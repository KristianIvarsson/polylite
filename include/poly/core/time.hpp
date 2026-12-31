//
// Copyright (c) 2025 Kristian Ivarsson
//
// Licensed under the MIT License. See https://opensource.org/licenses/MIT for details.
//

#pragma once

#include "tale.hpp"
#include "../node.hpp"

#include <chrono>
#include <cstdint>
#include <charconv>
#include <optional>
#include <string_view>

namespace poly_version
{
   //! replacement for std::chrono::parse (not yet in libc++ and also a bit for performance)
   namespace core::time
   {
      struct parser
      {
         std::string_view data;

         bool consume( const char sign)
         {
            if( ! data.starts_with( sign))
               return false;

            data.remove_prefix( 1);
            return true;
         }

         bool digits( unsigned& value, const std::size_t count)
         {
            if( data.size() < count)
               return false;

            const auto [stop, code] = std::from_chars( data.data(), data.data() + count, value);
            if( code != std::errc{} || stop != data.data() + count)
               return false;

            data.remove_prefix( count);
            return true;
         }

         auto fraction() -> std::optional< std::chrono::nanoseconds>
         {
            if( ! consume( '.'))
               return std::chrono::nanoseconds{ 0};

            if( data.empty() || data.front() < '0' || data.front() > '9')
               return {};

            std::int64_t nanos = 0;
            for( std::int64_t scale = std::chrono::nanoseconds::period::den / 10; ! data.empty() && data.front() >= '0' && data.front() <= '9'; scale /= 10)
            {
               nanos += ( data.front() - '0') * scale;
               data.remove_prefix( 1);
            }

            return std::chrono::nanoseconds{ nanos};
         }

         auto date() -> std::optional< std::chrono::year_month_day>
         {
            auto next = *this;
            unsigned year{}, month{}, day{};
            if( ! next.digits( year, 4) || ! next.consume( '-') || ! next.digits( month, 2) || ! next.consume( '-') || ! next.digits( day, 2))
               return {};

            const std::chrono::year_month_day result{ std::chrono::year{ static_cast< int>( year)}, std::chrono::month{ month}, std::chrono::day{ day}};
            if( ! result.ok())
               return {};

            *this = next;
            return result;
         }

         auto clock() -> std::optional< std::chrono::system_clock::duration>
         {
            auto next = *this;
            unsigned hour{}, minute{}, second{};
            if( ! next.digits( hour, 2) || ! next.consume( ':') || ! next.digits( minute, 2) || ! next.consume( ':') || ! next.digits( second, 2))
               return {};
            if( hour >= 24 || minute >= 60 || second >= 60)
               return {};

            const auto nanos = next.fraction();
            if( ! nanos)
               return {};

            *this = next;
            const auto total = std::chrono::hours{ hour} + std::chrono::minutes{ minute} + std::chrono::seconds{ second} + *nanos;
            return std::chrono::floor< std::chrono::system_clock::duration>( total);
         }

         auto offset() -> std::optional< std::chrono::minutes>
         {
            if( consume( 'Z'))
               return std::chrono::minutes{ 0};

            auto next = *this;
            const int sign = next.consume( '+') ? +1 : next.consume( '-') ? -1 : 0;
            unsigned hour{}, minute{};
            if( ! sign || ! next.digits( hour, 2))
               return {};
            next.consume( ':');
            if( ! next.digits( minute, 2) || hour >= 24 || minute >= 60)
               return {};

            *this = next;
            return sign * ( std::chrono::hours{ hour} + std::chrono::minutes{ minute});
         }

         auto operator() () -> std::optional< node::instant>
         {
            if( const auto moment = clock())
               return data.empty() ? std::optional< node::instant>{ node::local_time{ *moment}} : std::nullopt;

            const auto calendar = date();
            if( ! calendar)
               return {};
            if( data.empty())
               return node::local_date{ std::chrono::local_days{ *calendar}};

            if( ! consume( 'T'))
               return {};
            const auto moment = clock();
            if( ! moment)
               return {};
            if( data.empty())
               return node::local_datetime{ std::chrono::local_days{ *calendar} + *moment};

            const auto zone = offset();
            if( ! zone || ! data.empty())
               return {};

            return node::zoned_datetime{ std::chrono::sys_days{ *calendar} + *moment - *zone};
         }
      };
   } // core::time
} // poly_version
