import sys
import upywraptest

if not upywraptest.HasFunctionToCallable():
  print("SKIP")
  sys.exit(0)

# Special case because it will pass around the std::function
# directly, see FromPyObj< std::function >, but there's no way
# to test that specifically.
upywraptest.Func1(upywraptest.ToFunc1())

print(upywraptest.NoFunc())
upywraptest.ToFunc1()()
print(upywraptest.ToFunc2()(upywraptest.Simple(33)))
isEmpty = upywraptest.ToFunc3()
print(isEmpty(None))
print(isEmpty(lambda: 0))
