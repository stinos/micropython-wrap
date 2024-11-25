#ifndef MICROPYTHON_WRAP_DETAIL_FROMPYOBJ_H
#define MICROPYTHON_WRAP_DETAIL_FROMPYOBJ_H

#include "micropython.h"
#include "topyobj.h"
#include <functional>

namespace upywrap
{
  template< class T >
  struct SelectFromPyObj;

  //Test if the given type is a ClassWrapper< T >'s type
  template< class T >
  bool IsClassWrapperOfType( const mp_obj_type_t& type );

  //Retrieve ClassWrapper from mp_obj_t
  template< class T >
  struct ClassFromPyObj;

  //Extract Arg from mp_obj_t
  template< class Arg, class Tag = void >
  struct FromPyObj : std::false_type
  {
  };

  template<>
  struct FromPyObj< void > : std::true_type
  {
    static void Convert( mp_obj_t )
    {
    }
  };

  template<>
  struct FromPyObj< mp_obj_t > : std::true_type
  {
    static mp_obj_t Convert( mp_obj_t arg )
    {
      return arg;
    }
  };

  //Numeric conversion stuff.
  namespace detail
  {
    //Get absolute value, but also for unsigned types.
    template< class T, bool is_unsigned >
    struct Abs
    {
      static T abs( T t )
      {
        return t;
      }
    };

    template< class T >
    struct Abs< T, false >
    {
      static T abs( T t )
      {
        return std::abs( t );
      }
    };

    //No-op to use instead of BoundCheck or PositiveIntegerCheck.
    template< class S >
    struct NoCheck
    {
      static void Check( S )
      {
      }
    };

#ifdef max
  #undef max
#endif

    //Test that a numeric value of type S is smaller than or equal to the maximum value of type T,
    //raise OverflowError if not.
    template< class S, class T >
    struct BoundCheck
    {
      static_assert( std::is_arithmetic< S >::value && std::is_arithmetic< T >::value );

      static void Check( S source )
      {
        if( Abs< S, std::is_unsigned< S >::value >::abs( source ) > static_cast< S >( std::numeric_limits< T >::max() ) )
        {
          RaiseOverflowException( "Integer overflow" );
        }
      }
    };

    //Test that a value of type S is positive, raise TypeError if not.
    template< class S >
    struct PositiveIntegerCheck
    {
      static_assert( std::is_arithmetic< S >::value );

      static void Check( S source )
      {
        if( source < static_cast< S >( 0 ) )
        {
          RaiseTypeException( "Source integer must be positive" );
        }
      }
    };

    //Combine BoundCheck and PositiveIntegerCheck as needed.
    template< class S, class T >
    struct RangeCheck
    {
      using positive_check = typename std::conditional< ( std::is_unsigned< T >::value && !std::is_unsigned< S >::value ), PositiveIntegerCheck< S >, NoCheck< S > >::type;
      using range_check = typename std::conditional< ( sizeof( S ) > sizeof( T ) ), BoundCheck< S, T >, NoCheck< S > >::type;

      static void Check( S source )
      {
        positive_check::Check( source );
        range_check::Check( source );
      }
    };

    //Call RangeCheck and if that passes for a value of type S, return that value casted to type T.
    template< class T, class S >
    T checked_cast( S source )
    {
      RangeCheck< S, T >::Check( source );
      return static_cast< T >( source );
    }

    //Still supporting compilers without constexpr so use this for conditional compilation
    //which has to depend on a template type.
    template< typename T >
    struct DependOnT : std::true_type
    {
    };

    //uPy has no built-in conversion to unsigned integer.
    //Define it here so we can make use of the full range: we could also use
    //mp_obj_get_int but that only gives half of the range before overflowing
    //If arg is an mp_obj_int_t conversion is done via largeIntConv since the
    //implementation is different for 32bit and 64bit builds.
    //T is target type, and is used for checked_cast on the return value.
    template< class T, class LargeIntToT >
    T mp_obj_get_uint( mp_const_obj_t arg, LargeIntToT largeIntConv )
    {
      if( arg == mp_const_false )
      {
        return static_cast< T >( 0u );
      }
      else if( arg == mp_const_true )
      {
        return static_cast< T >( 1u );
      }
      else if( mp_obj_is_small_int( arg ) )
      {
        return checked_cast< T >( MP_OBJ_SMALL_INT_VALUE( arg ) );
      }
      else if( mp_obj_is_exact_type( arg, &mp_type_int ) )
      {
        return checked_cast< T >( largeIntConv( (mp_obj_int_t*) arg ) );
      }
      else
      {
        RaiseTypeException( arg, "unsigned integer" );
      }
#if !defined( _MSC_VER ) || defined( _DEBUG )
      return static_cast< T >( 0u );
#endif
    }

    //mpz -> mp_uint_t for use with mp_obj_get_uint, any mp_uint_t size
    inline mp_uint_t mpz_to_uint( const mp_obj_int_t* self )
    {
      mp_uint_t value;
      if( mpz_as_uint_checked( &self->mpz, &value ) )
      {
        return value;
      }
      RaiseOverflowException( "Value too large for integer" );
#if !defined( _MSC_VER ) || defined( _DEBUG )
      return 0u;
#endif
    }

    //mpz -> 64bit integer for use with mp_obj_get_uint, for 32bit mp_int_t.
    //T is only to make conditional compilation work, can be anything.
    template< class T >
    typename std::enable_if< ( DependOnT< T >::value && sizeof( mp_int_t ) == 4 ), std::uint64_t >::type mpz_to_64bit_int( const mp_obj_int_t* arg, bool is_signed )
    {
      static_assert( DependOnT< T >::value && MPZ_DIG_SIZE == 16, "Expected MPZ_DIG_SIZE == 16" );

      //see mpz_as_int_checked
      const std::uint64_t maxCalcThreshold = is_signed ? 140737488355327 : 281474976710655;

      auto i = &arg->mpz;
      if( !is_signed && i->neg )
      {
        RaiseTypeException( "Source integer must be unsigned" );
      }

      auto d = i->dig + i->len;
      std::uint64_t val = 0;

      while( d-- > i->dig )
      {
        if( val > maxCalcThreshold )
        {
          RaiseOverflowException( "Value too large for 64bit integer" );
        }
        val = ( val << MPZ_DIG_SIZE ) | *d;
      }

#ifdef _MSC_VER
  #pragma warning( disable : 4146 )
#endif
      if( i->neg )
      {
        val = -val;
      }
#ifdef _MSC_VER
  #pragma warning( default : 4146 )
#endif

      return val;
    }

    //Actual conversion, templated such that most of the FromPyObj implementations can all use the same code.
    //Basic principle: uPy mp_int_t is supposed to be 32 or 64 bit, conversion is provided for those 2 here
    //and it depends on the size which implementation is used. Getting 32bit or smaller integers is done
    //by calling Int32, getting 64bit by calling Int64. All narrowing casts and signed->unsigned are guarded.
    template< class T, size_t mp_int_t_size, bool t_is_unsigned >
    struct IntegerFromPyObj
    {
    };

    template< class T >
    struct IntegerFromPyObj< T, 4, false >
    {
      static T Int32( mp_obj_t arg )
      {
        return checked_cast< T >( mp_obj_get_int( arg ) );
      }

      static T Int64( mp_obj_t arg )
      {
        return mp_obj_get_uint< T >( arg, [] ( const mp_obj_int_t* s ) { return mpz_to_64bit_int< T >( s, true ); } );
      }
    };

    template< class T >
    struct IntegerFromPyObj< T, 4, true >
    {
      static T Int32( mp_obj_t arg )
      {
        return mp_obj_get_uint< T >( arg, mpz_to_uint );
      }

      static T Int64( mp_obj_t arg )
      {
        return mp_obj_get_uint< T >( arg, [] ( const mp_obj_int_t* s ) { return mpz_to_64bit_int< T >( s, false ); } );
      }
    };

    template< class T >
    struct IntegerFromPyObj< T, 8, false >
    {
      static T Int32( mp_obj_t arg )
      {
        return checked_cast< T >( mp_obj_get_int( arg ) );
      }

      static T Int64( mp_obj_t arg )
      {
        return checked_cast< T >( mp_obj_get_int( arg ) );
      }
    };

    template< class T >
    struct IntegerFromPyObj< T, 8, true >
    {
      static T Int32( mp_obj_t arg )
      {
        return mp_obj_get_uint< T >( arg, mpz_to_uint );
      }

      static T Int64( mp_obj_t arg )
      {
        return mp_obj_get_uint< T >( arg, mpz_to_uint );
      }
    };
  }

  template<>
  struct FromPyObj< bool > : std::true_type
  {
    static bool Convert( mp_obj_t arg )
    {
      return mp_obj_is_true( arg ) ? true : false;
    }
  };

  template< class T >
  struct FromPyObj< T, typename std::enable_if< ( std::is_integral< T >::value && !std::is_same< T, bool >::value && sizeof( T ) <= 4 ) >::type > : std::true_type
  {
    static_assert( sizeof( mp_int_t ) == sizeof( mp_uint_t ), "mp_int_t and mp_uint_t must have the same size" );

    static T Convert( mp_obj_t arg )
    {
      return detail::IntegerFromPyObj< T, sizeof( mp_int_t ), std::is_unsigned< T >::value >::Int32( arg );
    }
  };

  template< class T >
  struct FromPyObj< T, typename std::enable_if< ( std::is_integral< T >::value && !std::is_same< T, bool >::value && sizeof( T ) == 8 ) >::type > : std::true_type
  {
    static_assert( sizeof( mp_int_t ) == sizeof( mp_uint_t ), "mp_int_t and mp_uint_t must have the same size" );

    static T Convert( mp_obj_t arg )
    {
      return detail::IntegerFromPyObj< T, sizeof( mp_int_t ), std::is_unsigned< T >::value >::Int64( arg );
    }
  };

  template<>
  struct FromPyObj< double > : std::true_type
  {
    static double Convert( mp_obj_t arg )
    {
      return mp_obj_get_float( arg );
    }
  };

  template<>
  struct FromPyObj< float > : std::true_type
  {
    static float Convert( mp_obj_t arg )
    {
      return detail::checked_cast< float >( FromPyObj< double >::Convert( arg ) );
    }
  };

  template<>
  struct FromPyObj< std::string > : std::true_type
  {
    static std::string Convert( mp_obj_t arg )
    {
      size_t len;
      auto chars = mp_obj_str_get_data( arg, &len );
      return std::string( chars, len );
    }
  };

#if UPYWRAP_HAS_CPP17
  template<>
  struct FromPyObj< std::string_view > : std::true_type
  {
    static std::string_view Convert( mp_obj_t arg )
    {
      size_t len;
      auto chars = mp_obj_str_get_data( arg, &len );
      return std::string_view( chars, len );
    }
  };

  inline bool HasStringView()
  {
    return true;
  }
#else
  inline bool HasStringView()
  {
    return false;
  }
#endif

  template<>
  struct FromPyObj< const char* > : std::true_type
  {
    static const char* Convert( mp_obj_t arg )
    {
      return mp_obj_str_get_str( arg );
    }
  };

  #if UPYWRAP_HAS_CPP17
  template< class T >
  struct FromPyObj< std::optional< T > > : std::true_type
  {
    static std::optional< T > Convert( mp_obj_t arg )
    {
      if( arg == mp_const_none )
      {
        return std::nullopt;
      }
      return SelectFromPyObj< T >::type::Convert( arg );
    }
  };

  inline bool HasOptional()
  {
    return true;
  }
  #else
  inline bool HasOptional()
  {
    return false;
  }
  #endif

  template< class T >
  struct FromPyObj< std::vector< T > > : std::true_type
  {
    typedef std::vector< T > vec_type;

    static vec_type Convert( mp_obj_t arg )
    {
      size_t len;
      mp_obj_t* items;
      mp_obj_get_array( arg, &len, &items ); //works for list and tuple
      vec_type ret( len );
      std::transform( items, items + len, ret.begin(), SelectFromPyObj< T >::type::Convert );
      return ret;
    }
  };

  template< class K, class V >
  struct FromPyObj< std::map< K, V > > : std::true_type
  {
    typedef std::map< K, V > map_type;

    static map_type Convert( mp_obj_t arg )
    {
      map_type ret;
      const auto dict = static_cast< mp_obj_dict_t* >( MP_OBJ_TO_PTR( arg ) );
      const auto map = &dict->map;
      //this is basically dict_iter_next but that isn't exposed as an API method
      for( size_t i = 0 ; i < map->alloc ; ++i )
      {
        if( mp_map_slot_is_filled( map, i ) )
        {
          ret.emplace( SelectFromPyObj< K >::type::Convert( map->table[ i ].key ),
                       SelectFromPyObj< V >::type::Convert( map->table[ i ].value ) );
        }
      }
      return ret;
    }
  };

  template< template < class... > class TupleLike, class... A >
  struct TupleFromPyObj
  {
    using tuple_type = TupleLike< A... >;

    static tuple_type Convert( mp_obj_t arg )
    {
      size_t len;
      mp_obj_t* items;
      mp_obj_get_array( arg, &len, &items );
      if( len != sizeof...( A ) )
      {
        RaiseTypeException( "Not enough tuple elements" );
      }
      return make_it( items, make_index_sequence< sizeof...( A ) >() );
    }

    template< size_t... Indices >
    static tuple_type make_it( const mp_obj_t* args, index_sequence< Indices... > )
    {
      return tuple_type( SelectFromPyObj< A >::type::Convert( args[ Indices ] )... );
    }
  };

  template< class... A >
  struct FromPyObj< std::tuple< A... > > : TupleFromPyObj< std::tuple, A... >, std::true_type
  {
  };

  template< class A, class B >
  struct FromPyObj< std::pair< A, B > > : TupleFromPyObj< std::pair, A, B >, std::true_type
  {
  };

  namespace detail
  {
    /**
      * Wrap a uPy function call in an std::function.
      * If the function call is a bound method we need to make sure the uPy object is protected
      * from being GC'd as long as the corresponding std::function instance is alive: the uPy object
      * gets captured in the lambda and as such is stored in the std::function. However that is out
      * of reach for the GC mark phase so it might get sweeped leading to nasty crashes when the
      * function is called afterwards. Fix this by storing the uPy object in a PinPyObj: it will
      * have the same lifetime as the function then, no matter how many times it is copied.
      * For mp_obj_fun_builtin_fixed_t/mp_obj_fun_builtin_var_t calls these measures aren't
      * (shouldn't be?) needed since those:
      * - are either one of uPy's functions which are statically defined using MP_DEFINE_CONST_FUN_XXX
      *   so not even considered for GC since they are not on the heap
      * - or else point to a function created by ClassWrapper or FunctionWrapper and those
      *   are explicitly added to a uPy dict already to make sure they are never collected
      */
    template< class R, class... Args >
    struct MakeStdFun
    {
      typedef typename std::function< R( Args... ) > std_fun_type;
      typedef mp_obj_t( *py_fun_type )( typename project2nd< Args, mp_obj_t >::type... );

      static std_fun_type Native( const mp_obj_fun_builtin_fixed_t* nativeFun )
      {
        const auto nativeFunPtr = GetBuiltinFixedFun< py_fun_type >::Get( nativeFun );
        return std_fun_type(
          [nativeFunPtr] ( Args... args ) -> R
          {
            return SelectFromPyObj< R >::type::Convert( nativeFunPtr( ToPy< Args >( args )... ) );
          } );
      }

      static std_fun_type Native( const mp_obj_fun_builtin_var_t* nativeFun )
      {
        const auto nativeFunPtr = nativeFun->fun.var;
        return std_fun_type(
          [nativeFunPtr] ( Args... args ) -> R
          {
            //+1 to avoid zero-sized array which is illegal for msvc
            mp_obj_t objs[ sizeof...( Args ) + 1 ] = { ToPy< Args >( args )... };
            return SelectFromPyObj< R >::type::Convert( nativeFunPtr( sizeof...( Args ), objs ) );
          } );
      }

      static std_fun_type PythonFun( mp_obj_t fun )
      {
        const PinPyObj pin( fun );
        return std_fun_type(
          [pin] ( Args... args ) -> R
          {
            mp_obj_t objs[ sizeof...( Args ) + 1 ] = { ToPy< Args >( args )... };
            return SelectFromPyObj< R >::type::Convert( mp_call_function_n_kw( pin.Get(), sizeof...( Args ), 0, objs ) );
          } );
      }
    };

    template< class R, class... Args >
    struct MakeStdFunFromFixed
    {
      typedef MakeStdFun< R, Args... > make_fun;

      static bool CanConvert( const mp_obj_type_t* type )
      {
        return type == &mp_type_fun_builtin_0 ||
               type == &mp_type_fun_builtin_1 ||
               type == &mp_type_fun_builtin_2 ||
               type == &mp_type_fun_builtin_3;
      }

      static typename make_fun::std_fun_type Convert( mp_obj_base_t* obj )
      {
        return make_fun::Native( reinterpret_cast< mp_obj_fun_builtin_fixed_t* >( obj ) );
      }
    };

    template< class R, class... Args >
    struct NoStdFunFromFixed
    {
      typedef MakeStdFun< R, Args... > make_fun;
      typedef typename make_fun::std_fun_type std_fun_type;

      static bool CanConvert( const mp_obj_type_t* )
      {
        return false;
      }

      static std_fun_type Convert( mp_obj_base_t* )
      {
        return std_fun_type();
      }
    };
  }

  template< class R, class... Args >
  struct FromPyObj< std::function< R( Args... ) > > : std::true_type
  {
    typedef typename detail::MakeStdFun< R, Args... > make_fun;
    typedef typename make_fun::std_fun_type std_fun_type;
    //Conversion from mp_builtin_fixed_t can only be decide at runtime, but at compile time that conversion
    //already needs to be conditional because it won't compile for more than 3 arguments.
    typedef typename std::conditional<
      FitsBuiltinNativeFunction( sizeof...( Args ) ),
      typename detail::MakeStdFunFromFixed< R, Args... >,
      typename detail::NoStdFunFromFixed< R, Args... >
    >::type convert_from_builtin_fixed;

    static std_fun_type Convert( mp_obj_t arg )
    {
      if( arg == mp_const_none )
      {
        return std_fun_type();
      }
      const auto obj = reinterpret_cast< mp_obj_base_t* >( MP_OBJ_TO_PTR( arg ) );
      const auto type = obj->type;
      if( convert_from_builtin_fixed::CanConvert( type ) )
      {
        return convert_from_builtin_fixed::Convert( obj );
      }
      else if( type == &mp_type_fun_builtin_var )
      {
        const auto nativeFun = reinterpret_cast< mp_obj_fun_builtin_var_t* >( obj );
        return make_fun::Native( nativeFun );
      }
      else if( IsClassWrapperOfType< std_fun_type >( *type ) )
      {
        //If the argument is a ClassWrapper< std_fun_type > just get the function object
        //without any conversion. This is simpler and more performant than wrapping it as
        //a callable with PythonFun. But there's also another important aspect: it enables
        //passing std::function around between native methods without any uPy API calls
        //in between. Which is essential when the std::function is going to be used by
        //another thread: PythonFun creates an std::function using mp_call_function_n_kw.
        //That means it might allocate from the uPy heap and/or pystack and that is
        //undefined behavior when done from a different thread than the one running the
        //interpreter. Also the actual call of the std::function is done by CallReturn so
        //C++ exceptions get translated into nlr_jump, but that just crashes because there
        //is no corresponding nlr_push call first.
        return ClassFromPyObj< std_fun_type >::Convert( obj );
      }
      else
      {
        return make_fun::PythonFun( arg );
      }
    }
  };


  //Check if a qualifier for one of the supported FromPyObj types is supported -
  //this is the case if it's passed without being modified, i.e. by value, by const value of by const reference.
  //Note this only check qualifiers, whether actual type is supported is told by FromPyObj< T >::value.
  template< class T >
  struct IsSupportedFromPyObjQualifier : std::is_same< T, typename remove_all< T >::type >
  {
  };

  template< class T >
  struct IsSupportedFromPyObjQualifier< const T > : std::true_type
  {
  };

  template< class T >
  struct IsSupportedFromPyObjQualifier< const T& > : std::true_type
  {
  };

  //Select bewteen FromPyObj and ClassFromPyObj
  template< class T >
  struct SelectFromPyObj
  {
    typedef FromPyObj< typename remove_all< T >::type > builtin_type;
    typedef ClassFromPyObj< typename remove_all_const< T >::type > class_type;

    typedef typename std::conditional< builtin_type::value, IsSupportedFromPyObjQualifier< T >, std::true_type >::type is_valid_builtinq;
    static_assert( is_valid_builtinq::value, "Unsupported qualifier for builtin uPy types (must be passed by value or const reference)" );

    typedef typename std::conditional< builtin_type::value, builtin_type, class_type >::type type;
  };

#if UPYWRAP_USE_CHARSTRING
  template<>
  struct SelectFromPyObj< const char* >
  {
    typedef FromPyObj< const char* > type;
  };

  inline bool HasCharString()
  {
    return true;
  }
#else
  inline bool HasCharString()
  {
    return false;
  }
#endif

  template<>
  struct SelectFromPyObj< mp_obj_t >
  {
    typedef FromPyObj< mp_obj_t > type;
  };

  template< class T >
  auto FromPy( const mp_obj_t arg ) -> decltype( SelectFromPyObj< T >::type::Convert( arg ) )
  {
    return SelectFromPyObj< T >::type::Convert( arg );
  }

  //Helper for getting an argument in a function with variable number of arguments.
  template< class T >
  T FromPy( mp_uint_t numArgs, const mp_obj_t* args, mp_uint_t argIndex, const T& def )
  {
    return numArgs > argIndex ? FromPy< T >( args[ argIndex ] ) : def;
  }
}

#endif //#ifndef MICROPYTHON_WRAP_DETAIL_FROMPYOBJ_H
