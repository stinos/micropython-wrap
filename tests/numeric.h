#ifndef MICROPYTHON_WRAP_TESTS_NUMERIC_H
#define MICROPYTHON_WRAP_TESTS_NUMERIC_H

#include <cctype>

namespace upywrap
{
  size_t SizeOfLong()
  {
    return sizeof( long );
  }

  std::int8_t Int8( std::int8_t a )
  {
    return a;
  }

  std::uint8_t UInt8( std::uint8_t a )
  {
    return a;
  }

  std::int16_t Int16( std::int16_t a )
  {
    return a;
  }

  std::uint16_t UInt16( std::uint16_t a )
  {
    return a;
  }

  long Long( long a )
  {
    return a;
  }

  unsigned long ULong( unsigned long a )
  {
    return a;
  }

  std::int32_t Int32( std::int32_t a )
  {
    return a;
  }

  std::uint32_t UInt32( std::uint32_t a )
  {
    return a;
  }

  std::int64_t Int64( std::int64_t a )
  {
    return a;
  }

  std::uint64_t UInt64( std::uint64_t a )
  {
    return a;
  }

  long long LongLong( long long a )
  {
    return a;
  }

  unsigned long long ULongLong( unsigned long long a )
  {
    return a;
  }

  float Float( float a )
  {
    return a;
  }

  double Double( double a )
  {
    return a;
  }
}

#endif //#ifndef MICROPYTHON_WRAP_TESTS_NUMERIC_H
