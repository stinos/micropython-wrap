import upywraptest
import gc

# The gc isn't entirely deterministic and without these extra allocations some ports/builds might not
# collect x. E.g. it's not uncommon a windows build works whereas a unix build does, or an x64 build does
# but an x86 one does not, and so on.
# This usually happens because the pointer value still happens to linger in the C stack somewhere, possibly
# in a piece of memory which isn't yet overwritten by new stack usage. The result being that
# gc_helper_collect_regs_and_stack discovers the pointer value and thinks the object is still in use.
# So, a function call and some allocations seems to fix that.
a = 1
b = 2
c = 3

def allocate_some():
  d = [a] * 100  # noqa
  e = [3] * 100  # noqa
  f = [4] * 100  # noqa

def fun():
  x = upywraptest.Context()  # noqa

fun()
allocate_some()

gc.collect()
