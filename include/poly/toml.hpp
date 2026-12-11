//
// Copyright (c) 2025 Kristian Ivarsson
//
// Licensed under the MIT License. See https://opensource.org/licenses/MIT for details.
//

#pragma once

#include "core/heap.hpp"
#include "core/help.hpp"
#include "core/lint.hpp"
#include "core/load.hpp"
#include "core/save.hpp"

#include <locale>
#include <vector>
#include <istream>
#include <string_view>

namespace poly_version
{
   namespace toml
   {
      namespace detail
      {
         constexpr auto bare = [] ( const auto sign)
         {
            return core::help::is::alnum( sign) || core::help::is::some< '_', '-'>( sign);
         };

         template< core::type::byte unit, core::load::pipe::source origin>
         struct parser : core::load::parser< unit, origin>
         {
            using base = core::load::parser< unit, origin>;
            using base::base;
            using base::mark;
            using base::done;
            using base::drop;
            using base::full;
            using base::good;
            using base::halt;
            using base::pull;
            using base::peek;
            using base::read;
            using base::rest;
            using base::skip;
            using base::test;

            auto operator()() -> node
            {
               node nrv = node::object{};

               auto where = &nrv;

               while( true)
               {
                  auto keys = this->keys();

                  if( keys.empty())
                  {
                     tidy(); 
                     done();
                     return nrv;
                  }
                  
                  if( const auto next = pick(); next == '=')
                  {
                     slot( where, std::move( keys));
                  }
                  else
                  {
                     test( ']', next);

                     where = &nrv;

                     for( auto&& name : keys | std::views::take( keys.size() - 1) | std::views::as_rvalue)
                        if( where = &(*where)[ std::move( name)]; where->is_array() && ! where->as_array().empty())
                           where = &where->as_array().back();

                     where = &(*where)[ std::move( keys.back())];

                     if( peek() == ']')
                     {
                        ++mark; // ']'

                        if( ! where->is_array())
                           *where = node::array{};
                        
                        where = &where->as_array().emplace_back( node::object{});
                     }
                     else
                     {
                        if( ! where->is_object())
                           *where = node::object{};
                     }
                  }
               }
            }

         private:

            core::heap< node::array> item{};

            auto spot() -> node
            {
               switch( peep())
               {
               case '{':
                  return table();
               case '[':
                  return array();
               case '"':
                  return basic();
               case '\'':
                  return literal();
               case 't': case 'f':
                  return simple();
               default:
                  return scalar();
               }
            }

            void slot( node* what, auto&& keys)
            {
               for( auto&& name : keys)
                  what = &(*what)[ std::move( name)];

               if( what->is_nothing())
                  *what = spot();
               else
                  [[unlikely]] halt( "duplicate key");
            }

            auto name()
            {
               switch( peep())
               {
               case '"': 
                  return basic();
               case '\'':
                  return literal();
               default:
                  return read( bare);
               }
            }

            auto keys() -> std::vector< node::object::key_type>
            {
               if( peep() == '[') ++mark; // '['
               if( peek() == '[') ++mark; // '['

               std::vector< node::string> nrv;

               while( good())
               {
                  nrv.push_back( name());

                  if( peep() == '.')
                     ++mark; // '.'
                  else
                     break;
               }

               return nrv;
            }

            void tidy()
            {
               skip();

               if( peek() == '#')
                  rest(), tidy();
            }

            void snip()
            {
               if( peek() == '\r') drop();
               if( peek() == '\n') drop();
            }

            char pick()
            {
               return tidy(), pull();
            }

            char peep()
            {
               return tidy(), peek();
            }

            auto cast( const auto sign) -> std::int32_t
            {
               switch( sign)
               {
               case 'U': return full();
               default:  return base::cast( sign);
               }
            }

            auto table() -> node::object
            {
               ++mark; // '{'

               node root = node::object{};

               if( peep() != '}')
               {
                  while( true)
                  {
                     auto keys = this->keys();

                     test( '=', pick());

                     slot( &root, std::move( keys));

                     if( const auto sign = pick(); sign != ',')
                     {
                        test( '}', sign);
                        break;
                     }
                  }
               }
               else
               {
                  ++mark; // '}'
               }

               return std::move( root).as_object();
            }

            auto array() -> node::array
            {
               ++mark; // '['

               const auto from = item.base();

               if( peep() != ']')
                  while( true)
                  {
                     item.push( spot());

                     if( const auto sign = pick(); sign != ',')
                     {
                        test( ']', sign);
                        break;
                     }
                  }
               else
                  ++mark; // ']'

               return item.seal( from);
            }

            auto multi_basic() -> node::string
            {
               drop(); // '"'
               snip();

               std::string nrv;

               while( true)
               {
                  read( core::help::till::quot, nrv);

                  if( pull() == '"')
                  {
                     if( peek() != '"' && nrv.ends_with( R"("")"))
                     {
                        nrv.erase( nrv.size() - 2);
                        return nrv;
                     }

                     nrv.push_back( '"');
                  }
                  else
                  {
                     if( core::help::is::white( peek()))
                        skip();
                     else
                        nrv.append( core::help::transform::point( cast( pull())));
                  }
               }
            }

            auto unary_basic() -> node::string
            {
               std::string nrv;

               while( true)
               {
                  read( core::help::till::quot, nrv);

                  if( pull() == '"')
                     return nrv;

                  nrv.append( core::help::transform::point( cast( pull())));
               }
            }

            auto basic() -> node::string
            {
               if( ++mark, peek() == '"')
                  if( ++mark, peek() != '"')
                     return {};

               if( peek() == '"')
                  return multi_basic();
               else
                  return unary_basic();
            }

            auto multi_literal() -> node::string
            {
               drop(); // '\''
               snip();

               std::string nrv;

               while( true)
               {
                  read( core::help::till::apos, nrv);

                  pull(); // '\''

                  if( peek() != '\'' && nrv.ends_with( R"('')"))
                  {
                     nrv.erase( nrv.size() - 2);
                     return nrv;
                  }

                  nrv.push_back( '\'');
               }
            }

            auto unary_literal() -> node::string
            {
               std::string nrv;

               read( core::help::till::apos, nrv);

               pull(); // '\''

               return nrv;
            }

            auto literal() -> node::string
            {
               if( ++mark, peek() == '\'')
                  if( ++mark, peek() != '\'')
                     return {};

               if( peek() == '\'')
                  return multi_literal();
               else
                  return unary_literal();
            }

            node simple()
            {
               switch( pull())
               {
               case 't': test( "rue");  return true;
               case 'f': test( "alse"); return false;
               }

               [[unlikely]] halt( "unexpected data");
            }

            node scalar()
            {
               auto data = read( []( const auto sign)
                  {
                     return core::help::is::alnum( sign) || core::help::is::some< '.', '+', '-', '_', ':'>( sign);
                  });

               std::erase( data, '_');

               if( auto result = core::help::transform::number( data))
                  return std::move( *result);

               if( auto result = core::help::transform::instant( data))
                  return std::move( *result);

               [[unlikely]] halt( "unexpected data");
            }
         };


      } // detail

      auto parse( auto&& source)
      {
         return core::load::make::source< detail::parser>( source)();
      }


      namespace detail
      {
         template< typename type>
         concept number = std::same_as< type, node::integer> || std::same_as< type, node::decimal>;

         struct numeric : std::numpunct< char>
         {
            char do_thousands_sep()   const override { return '_'; }
            std::string do_grouping() const override { return "\3"; }
         };

         template< core::type::byte unit, core::save::pipe::target output, bool posh>
         struct writer : core::save::writer< unit, output>
         {
            using base = core::save::writer< unit, output>;
            using base::base;
            using base::cast;
            using base::flat;
            using base::halt;
            using base::copy;
            using base::push;
            using base::time;
            using base::wrap;

            std::vector< std::string_view> stack{};

            void operator() ( const node& node)
            {
               if( node.is_object())
                  (*this)( node.as_object());
               else
                  // create an object
                  (*this)( node::object{ { {}, node}});
            }

            void operator() ( const node::object& node)
            {
               if( node.empty() || ! std::ranges::all_of( node, section, &node::object::value_type::second))
                  table();

               body( node);
            }

            void operator() ( const node::array& node)
            {
               auto comma = [this] ( auto& tail)
               {
                  if( --tail) copy( ", ");
               };


               if( node.empty() || trivial( node) || ! std::ranges::all_of( node, &node::is_object))
               {
                  push( '[');
                  auto commas = node.size();
                  for( const auto& data : node)
                  {
                     place( data);
                     comma( commas);
                  }
                  push( ']');
               }
               else
               {
                  auto section = [&]
                  {
                     for( const auto& what : node)
                     {
                        array();
                        body( what.as_object());
                     }
                  };

                  if constexpr( posh)
                  {
                     section();
                  }
                  else
                  {
                     if( shallow( node))
                     {
                        push( '[');
                        auto tail = node.size();
                        for( const auto& data : node)
                        {
                           copy( "{ ");
                           auto commas = data.as_object().size();
                           for( const auto& [ name, val] : data.as_object())
                           {
                              key( name);
                              copy( " = ");
                              std::visit( *this, val);
                              comma( commas);
                           }
                           copy( " }");
                           comma( tail);
                        }
                        push( ']');
                     }
                     else
                     {
                        section();
                     }
                  }
               }
            }

            void operator() ( const node::nothing)
            {
               copy( R"("null")");
            }

            void operator() ( const node::boolean node)
            {
               copy( node ? "true" : "false");
            }

            void operator() ( const number auto& node)
            {
               if constexpr( posh)
               {
                  static const std::locale locale{ std::locale::classic(), new numeric{}};
                  copy( std::format( locale, "{:L}", node));
               }
               else
               {
                  copy( std::format( "{}", node));
               }
            }

            void operator() ( const node::instant& node)
            {
               std::visit( [ this]( const auto& data) { this->time( data); }, node);
            }

            void operator() ( const node::string& node)
            {
               if constexpr( posh)
                  if( ! node.contains( '\'') && std::ranges::none_of( node, []( const auto sign){ return core::help::is::cntrl( sign); }))
                     return push( '\''), copy( node), push( '\'');

               push( '"'), cast( node), push( '"');
            }

            void operator() ( const node::binary& node)
            {
               if constexpr( posh)
               {
                  copy( "'''");
                  wrap( node);
                  copy( "'''");
               }
               else
               {
                  push( '"');
                  flat( node);
                  push( '"');
               }
            }

         private:

            void key( const auto& name)
            {
               if( ! name.empty() && std::ranges::all_of( name, bare))
                  copy( name); // bare key
               else
                  (*this)( node::string{ name}); // quoted key
            }

            void place( const node& node)
            {
               if( node.is_trivial())
                  return std::visit( *this, node);

               if( node.is_object())
               {
                  copy( "{ ");
                  auto tail = node.as_object().size();
                  for( const auto& [ name, data] : node.as_object())
                  {
                     key( name);
                     copy( " = ");
                     place( data);
                     if( --tail) copy( ", ");
                  }
                  copy( " }");
               }

               if( node.is_array())
               {
                  push( '[');
                  auto tail = node.as_array().size();
                  for( const auto& what : node.as_array())
                  {
                     place( what);
                     if( --tail) copy( ", ");
                  }
                  push( ']');
               }
            }

            void glean( const std::size_t from)
            {
               auto point = stack.size() - from;
               for( const auto& name : stack | std::views::drop( from))
               {
                  key( name);
                  if( --point) push( '.');
               }
            }

            //! the members of a table, where sections before the last value are written as dotted keys to keep the order
            void body( const node::object& node)
            {
               const auto tail = std::ranges::find_last_if_not( node, section, &node::object::value_type::second);
               const auto stop = tail.empty() ? node.begin() : std::next( tail.begin());
               const auto from = stack.size();

               for( const auto& [ name, data] : std::ranges::subrange( node.begin(), stop))
               {
                  stack.emplace_back( name);
                  chain( from, data);
                  stack.pop_back();
               }

               for( const auto& [ name, data] : std::ranges::subrange( stop, node.end()))
               {
                  stack.emplace_back( name);
                  std::visit( *this, data);
                  stack.pop_back();
               }
            }

            void chain( const std::size_t from, const node& data)
            {
               if( data.is_object() && ! data.as_object().empty())
               {
                  for( const auto& [ name, item] : data.as_object())
                  {
                     stack.emplace_back( name);
                     chain( from, item);
                     stack.pop_back();
                  }
               }
               else
               {
                  glean( from);
                  copy( " = ");
                  section( data) ? place( data) : std::visit( *this, data);
                  push( '\n');
               }
            }

            void table()
            {
               if( !stack.empty())
               {
                  copy( "\n[");
                  glean( 0);
                  copy( "]\n");
               }
            }

            void array()
            {
               if( !stack.empty())
               {
                  copy( "\n[[");
                  glean( 0);
                  copy( "]]\n");
               }
            }

            static bool trivial( const node& what) noexcept
            {
               if( what.is_trivial()) return true;
               if( what.is_object()) return false;
               return std::ranges::any_of( what.as_array(), trivial);
            }

            static bool shallow( const node::array& array) noexcept
            {
               return std::ranges::all_of( array, [] ( const node& what)
                  {
                     return what.is_object() && std::ranges::all_of( what.as_object(), trivial, &node::object::value_type::second);
                  });
            }

            static bool section( const node& what) noexcept
            {
               if( what.is_object()) return true;
               if( ! what.is_array() || what.as_array().empty()) return false;
               if( ! std::ranges::all_of( what.as_array(), &node::is_object)) return false;
               if constexpr( posh) return true;
               else return ! shallow( what.as_array());
            }

         };


         template< bool posh>
         auto write( const node& root, auto&& target)
         {
            core::save::make::target< writer, posh>( target)( root);
         }


         // the default write function
         template< bool posh>
         auto write( const node& root)
         {
            std::string target;
            write< posh>( root, target);
            return target;
         }

      } // detail

      inline namespace elegant
      {
         auto write( auto&&... parameters)
         {
            return detail::write< true>( std::forward< decltype( parameters)>( parameters)...);
         }
      } // elegant

      namespace compact
      {
         auto write( auto&&... parameters)
         {
            return detail::write< false>( std::forward< decltype( parameters)>( parameters)...);
         }
      } // compact

      namespace detail
      {
         struct rule : core::lint::rule
         {
            template< typename type>
            static constexpr bool block = core::type::some< type, node::nothing, node::binary>;
            static constexpr bool table = true;
            static constexpr auto multi = [](const auto&) { return false; };
         };
      } // detail

      decltype( auto) check( auto&& data)
      {
         return core::lint::test< detail::rule>( std::forward< decltype( data)>( data));
      }
   } // toml

} // version
