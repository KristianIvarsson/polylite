//
// Copyright (c) 2025 Kristian Ivarsson
//
// Licensed under the MIT License. See https://opensource.org/licenses/MIT for details.
//

#pragma once

#include "core/help.hpp"
#include "core/lint.hpp"
#include "core/load.hpp"
#include "core/save.hpp"

#include <format>
#include <string>
#include <charconv>
#include <string_view>

namespace poly_version
{
   namespace ini
   {
      namespace detail
      {
         constexpr auto crop = [] ( std::string_view data)
         {
            while( ! data.empty() && core::help::is::white( data.front())) data.remove_prefix( 1);
            while( ! data.empty() && core::help::is::white( data.back())) data.remove_suffix( 1);
            return data;
         };

         template< core::type::byte unit, core::load::pipe::source origin>
         struct parser : core::load::parser< unit, origin>
         {
            using base = core::load::parser< unit, origin>;
            using base::base;
            using base::drop;
            using base::good;
            using base::halt;
            using base::read;
            using base::test;

            enum class form { skip, pair, head, lone };

            auto operator()() -> node
            {
               node nrv = node::object{};

               auto item = &nrv;
               auto idle = false;

               const auto wake = [ &] -> node&
               {
                  if( std::exchange( idle, false))
                     item = &(*item)[ item->as_array().size()];
                  return *item;
               };

               while( good())
               {
                  const auto text = next();

                  switch( sort( text))
                  {
                  case form::skip: break;
                  case form::pair: pair( wake(), text); break;
                  case form::head: item = &head( nrv, text), idle = item->is_array(); break;
                  case form::lone: lone( wake(), text); break;
                  }
               }

               return nrv;
            }

         private:

            static auto sort( const std::string_view data) -> form
            {
               const auto line = crop( data);

               if( line.empty() || core::help::is::some< ';', '#'>( line.front()))
                  return form::skip;

               // a = within a trailing comment does not make a pair
               if( data.find( '=') < data.find_first_of( ";#"))
                  return form::pair;

               // only digits up to the first ] is an index of the current node, such as [0] or [0].k
               if( line.front() == '[' && ! digits( line))
                  return form::head;

               return form::lone;
            }

            //! only digits up to the first ], such as [0], [0][] or [0].k
            static bool digits( const std::string_view data)
            {
               return std::ranges::all_of( crop( data.substr( 1, data.find( ']') - 1)), core::help::is::digit< char>);
            }

            //! the line without a trailing comment
            static auto text( const std::string_view data)
            {
               return crop( data.substr( 0, data.find_first_of( ";#")));
            }

            //! where a trailing empty [] starts, or npos if there is none
            static auto open( const std::string_view data) -> std::size_t
            {
               const auto stop = data.rfind( '[');

               if( stop == std::string_view::npos || ! data.ends_with( ']'))
                  return std::string_view::npos;

               if( ! crop( data.substr( stop + 1, data.size() - stop - 2)).empty())
                  return std::string_view::npos;

               return stop;
            }

            void pair( node& where, const std::string_view data)
            {
               const auto stop = data.find( '=');
               const auto path = crop( data.substr( 0, stop));

               // an empty path is the current node itself
               ( path.empty() ? where : fill( where, path)) = value( data.substr( stop + 1));
            }

            auto head( node& where, const std::string_view data) const -> node&
            {
               const auto head = text( data);

               test( ']', head.back());

               const auto path = crop( head.substr( 1, head.size() - 2));
               const auto stop = open( path);

               auto& what = stop ? walk( where, path.substr( 0, stop)) : where;

               item( what, stop);

               return what;
            }

            //! a path without = is an empty array if it ends with [] and otherwise an empty object
            void lone( node& where, const std::string_view data) const
            {
               const auto line = text( data);
               const auto stop = open( line);
               const auto path = line.substr( 0, stop);

               // a sole [] is the current node itself
               item( path.empty() ? where : walk( where, path), stop);
            }

            //! an array if the path ends with [] and otherwise an object, unless it already is one
            static void item( node& data, const std::size_t stop)
            {
               if( stop == std::string_view::npos && ! data.is_object())
                  data = node::object{};

               if( stop != std::string_view::npos && ! data.is_array())
                  data = node::array{};
            }

            auto next() -> std::string
            {
               auto nrv = read( core::help::till::line);
               if( good()) drop(); // '\n'
               if( nrv.ends_with( '\r')) nrv.pop_back();
               return nrv;
            }

            //! a path that ends with a name adds that name anew, so a repeated key keeps every value
            auto fill( node& where, std::string_view path) const -> node&
            {
               path = crop( path);

               const auto stop = path.find_last_of( ".[]");

               if( stop != std::string_view::npos && path[ stop] != '.')
               {
                  return walk( where, path);
               }
               else
               {
                  auto& what = stop != std::string_view::npos ? walk( where, path.substr( 0, stop)) : where;

                  if( ! what.is_object())
                     what = node::object{};

                  return what.as_object().emplace( node::string{ crop( path.substr( stop + 1))}, node{})->second;
               }
            }

            auto walk( node& where, std::string_view path) const -> node&
            {
               path = crop( path);

               auto here = &where;

               // a path without a leading name refers to the current node
               auto lead = path.starts_with( '[');

               while( true)
               {
                  if( ! std::exchange( lead, false))
                  {
                     const auto name = path.substr( 0, path.find_first_of( ".["));

                     here = &(*here)[ node::string{ crop( name)}];
                     path.remove_prefix( name.size());
                  }

                  while( path.starts_with( '['))
                  {
                     const auto stop = path.find( ']');

                     test( ']', stop < path.size() ? path[ stop] : '\0');
                     
                     const auto data = crop( path.substr( 1, stop - 1));
                     path = crop( path.substr( stop + 1));

                     here = &step( *here, data);
                  }

                  if( path.empty())
                     return *here;

                  test( '.', path.front());

                  path.remove_prefix( 1); // '.'
               }
            }

            //! an empty index appends a new element, and an index beyond that is rejected to prevent gaps
            auto step( node& where, const std::string_view data) const -> node&
            {
               const auto size = where.is_array() ? where.as_array().size() : 0;
               const auto spot = data.empty() ? size : index( data);

               if( spot > size) [[unlikely]] halt( "invalid index");

               return where[ spot];
            }

            auto index( const std::string_view data) const -> std::size_t
            {
               std::size_t nrv{};

               if( const auto [ stop, code] = std::from_chars( data.data(), data.data() + data.size(), nrv); code != std::errc{} || stop != data.data() + data.size())
                  [[unlikely]] halt( "invalid index");

               return nrv;
            }

            auto cast( const char sign) const -> char
            {
               switch( sign)
               {
               case 'n':  return '\n';
               case 't':  return '\t';
               case 'b':  return '\b';
               case '\\': return '\\';
               case '"':  return '"';
               default: [[unlikely]] halt( "invalid escape character");
               }
            }

            auto value( std::string_view data) -> node
            {
               std::string nrv;
               std::string more;
               std::size_t keep{};
               bool quote{};

               data = crop( data);

               while( ! data.empty())
               {
                  const auto sign = data.front();
                  data.remove_prefix( 1);

                  if( ! quote && core::help::is::some< ';', '#'>( sign))
                     break;

                  if( sign == '"')
                     quote = ! quote;
                  else if( sign != '\\')
                     nrv.push_back( sign);
                  else if( ! data.empty())
                     nrv.push_back( cast( data.front())), data.remove_prefix( 1);
                  else
                     data = more = next();

                  // unquoted whitespace at the end is dropped
                  if( quote || ! core::help::is::white( sign))
                     keep = nrv.size();
               }

               if( quote) [[unlikely]] halt( "invalid quoting");

               nrv.resize( keep);
               return nrv;
            }
         };
      } // detail

      namespace detail
      {
         template< core::type::byte unit, core::save::pipe::target output>
         struct writer : core::save::writer< unit, output>
         {
            using base = core::save::writer< unit, output>;
            using base::base;
            using base::copy;
            using base::flat;
            using base::push;
            using base::time;

            void operator() ( const node& node)
            {
               if( ! grid( node))
                  pair( node);

               if( listed( node))
                  push( '\n');

               grid( node) ? block( node.as_array()) : part( node);
            }

            void operator() ( const node::object& node)
            {
               const bool lines = std::ranges::any_of( node, listed, &node::object::value_type::second);
               const bool title = ! path.empty() && ( node.empty() || lines);

               if( title)
                  head();

               for( const auto& [ name, data] : node)
               {
                  line.assign( name);
                  if( ! grid( data))
                     pair( data);
               }

               if( title || lines)
                  push( '\n');

               for( const auto& [ name, data] : node)
               {
                  const auto size = path.size();
                  if( size) path.push_back( '.');
                  path.append( name);
                  grid( data) ? block( data.as_array()) : part( data);
                  path.resize( size);
               }
            }

            void operator() ( const node::array& node)
            {
               // otherwise the elements are written as lines only
               if( ordered( node))
               {
                  const auto bare = simple( node);

                  for( std::size_t index{}; const auto& data : node)
                  {
                     const auto size = path.size();
                     path.append( slot( bare, index++));
                     part( data);
                     path.resize( size);
                  }
               }
            }

            void operator() ( const node::nothing)
            {
               copy( "null");
            }

            void operator() ( const node::instant& node)
            {
               std::visit( [ this]( const auto& data) { this->time( data); }, node);
            }

            void operator() ( const node::string& node)
            {
               const bool quote = node.starts_with( ' ') || node.ends_with( ' ') || node.find_first_of( ";#\r\v\f") != std::string::npos;

               if( quote) push( '"');
               cast( node);
               if( quote) push( '"');
            }

            void operator() ( const node::binary& node)
            {
               flat( node);
            }

            void operator() ( const auto& node)
            {
               copy( std::format( "{}", node));
            }

         private:

            std::string line{};
            std::string path{};
            //! objects are written as dotted lines, within an array that is not ordered
            bool spread{};

            void cast( const std::string_view data)
            {
               for( const auto sign : data)
                  switch( sign)
                  {
                  case '\\': copy( R"(\\)"); break;
                  case '"':  copy( R"(\")"); break;
                  case '\n': copy( R"(\n)"); break;
                  case '\t': copy( R"(\t)"); break;
                  case '\b': copy( R"(\b)"); break;
                  default:   push( sign); break;
                  }
            }

            void pair( const node& data)
            {
               std::visit( [ this]( const auto& item) { this->pair( item); }, data);
            }

            void pair( const node::object& data)
            {
               if( spread && data.empty())
                  copy( line), push( '\n');

               if( spread)
                  for( const auto& [ name, item] : data)
                  {
                     const auto size = line.size();
                     line.append( "."), line.append( name);
                     pair( item);
                     line.resize( size);
                  }
            }

            void pair( const node::array& data)
            {
               if( data.empty())
                  copy( line), copy( "[]\n");

               const auto keep = std::exchange( spread, spread || ! ordered( data));
               const auto bare = ! spread && simple( data);

               for( std::size_t index{}; const auto& item : data)
               {
                  const auto size = line.size();
                  line.append( slot( bare, index++));
                  pair( item);
                  line.resize( size);
               }

               spread = keep;
            }

            void pair( const auto& data)
            {
               copy( line);
               copy( line.empty() ? "= " : " = ");
               (*this)( data);
               push( '\n');
            }

            void part( const node& data)
            {
               if( data.is_compound())
                  std::visit( *this, data);
            }

            static bool lined( const node& data) noexcept
            {
               if( data.is_trivial()) return true;
               if( data.is_object()) return false;
               return data.as_array().empty() || std::ranges::any_of( data.as_array(), lined);
            }

            static bool nested( const node& data) noexcept
            {
               if( data.is_trivial()) return false;
               if( data.is_object()) return true;
               return std::ranges::any_of( data.as_array(), nested);
            }

            static bool single( const node& data) noexcept
            {
               return data.is_object() && ! data.as_object().empty() && std::ranges::none_of( data.as_object(), []( const auto& item) { return grid( item) || nested( item); }, &node::object::value_type::second);
            }

            //! no object anywhere within
            static bool plain( const node& data) noexcept
            {
               if( data.is_trivial()) return true;
               if( data.is_object()) return false;
               return std::ranges::all_of( data.as_array(), plain);
            }

            //! an array of arrays without objects, written as one section per inner array
            static bool grid( const node& data) noexcept
            {
               return data.is_array() && ! data.as_array().empty() && std::ranges::all_of( data.as_array(), &node::is_array) && plain( data);
            }

            //! a value written as lines in the block of its parent
            static bool listed( const node& data) noexcept
            {
               return ! grid( data) && lined( data);
            }

            void head()
            {
               copy( "["), copy( path), copy( "]\n");
            }

            void block( const node::array& data)
            {
               for( const auto& item : data)
               {
                  const auto size = path.size();
                  path.append( "[]");
                  head();
                  line.clear();
                  pair( item);
                  push( '\n');
                  path.resize( size);
               }
            }

            //! every element is written exactly once and in order, so appending with [] is unambiguous
            static bool simple( const node::array& data) noexcept
            {
               return std::ranges::all_of( data, &node::is_trivial) || std::ranges::all_of( data, single);
            }

            //! the elements written as lines come before those written as sections, so the two phases keep the order
            static bool ordered( const node::array& data) noexcept
            {
               return std::ranges::is_partitioned( data, lined);
            }

            static auto slot( const bool bare, const std::size_t index) -> std::string
            {
               return bare ? "[]" : std::format( "[{}]", index);
            }
         };
      } // detail

      auto parse( auto&& source)
      {
         return core::load::make::source< detail::parser>( source)();
      }

      auto write( const node& root, auto&& target)
      {
         core::save::make::target< detail::writer>( target)( root);
      }

      // the default write function
      auto write( const node& root)
      {
         std::string target;
         write( root, target);
         return target;
      }

      namespace detail
      {
         struct rule : core::lint::rule
         {
            static constexpr auto label = [] ( const std::string_view data)
               {
                  if( data.empty()) return false;
                  if( core::help::is::white( data.front()) || core::help::is::white( data.back())) return false;
                  if( std::ranges::all_of( data, []( const auto sign) { return core::help::is::digit( sign); })) return false;
                  return std::ranges::none_of( data, [] ( const auto sign)
                     {
                        return core::help::is::cntrl( sign) || core::help::is::some< '.', '[', ']', '=', ';', '#'>( sign);
                     });
               };
            static constexpr auto multi = [](const node& data) { return data.is_trivial(); };
         };
      } // detail

      decltype( auto) check( auto&& data)
      {
         return core::lint::test< detail::rule>( std::forward< decltype( data)>( data));
      }
   } // ini
} // poly_version
