import gc
import upywraptest

# See comment in finalizer.py as to why this is needed.
def allocate_some():
  d = [1] * 100  # noqa
  e = [3] * 100  # noqa
  f = [4] * 100  # noqa

def TestRefCount(getObject):
  simpleCollection = upywraptest.SimpleCollection()
  simpleCollection.Add(getObject())
  for i in range(20):
    allocate_some()
    if simpleCollection.Reference(0) == 1:
      print('collect did reclaim object', i)
      break
    gc.collect()
  else:
    print('collect did not reclaim object')

if __name__ == '__main__':
  TestRefCount(lambda: upywraptest.Simple(1))
