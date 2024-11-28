#ifndef MICROPYTHON_WRAP_TESTS_EXCEPTION_H
#define MICROPYTHON_WRAP_TESTS_EXCEPTION_H

#include <stdexcept>
#include <string>

namespace upywrap
{
#if UPYWRAP_USE_EXCEPTIONS
  void Throw( const std::string& what )
  {
    throw std::runtime_error( what.data() );
  }
#endif
}

#endif //#ifndef MICROPYTHON_WRAP_TESTS_EXCEPTION_H
