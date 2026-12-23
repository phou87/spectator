// The other tests go deep, and this one goes wide: it calls the many small
// functions that are easy to forget.
//
// The code in every_member_steps.h is compiled twice. The first time, "lib"
// means our library, and the second time it means the real one. Both write down
// what they get, and in the end those notes should be the same.

#include <spectator/algorithm>
#include <spectator/array>
#include <spectator/bitset>
#include <spectator/deque>
#include <spectator/forward_list>
#include <spectator/functional>
#include <spectator/iterator>
#include <spectator/list>
#include <spectator/map>
#include <spectator/memory>
#include <spectator/queue>
#include <spectator/set>
#include <spectator/stack>
#include <spectator/stdexcept>
#include <spectator/string>
#include <spectator/tuple>
#include <spectator/unordered_map>
#include <spectator/unordered_set>
#include <spectator/vector>
#include <algorithm>
#include <array>
#include <bitset>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <queue>
#include <set>
#include <stack>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "check.h"

typedef std::vector<std::string> Notes;

namespace with_ours {
namespace lib = spectator;
#include "every_member_steps.h"
}

namespace with_the_real_one {
namespace lib = std;
#include "every_member_steps.h"
}

int main()
{
    const Notes ours = with_ours::allNotes();
    const Notes real = with_the_real_one::allNotes();
    CHECK(ours.size() == real.size());
    for (std::size_t i = 0; i < ours.size() && i < real.size(); ++i) {
        CHECK(ours[i] == real[i]);
        if (ours[i] != real[i])
            ::printf("    ours: %s\n    real: %s\n", ours[i].c_str(), real[i].c_str());
    }
    return finish("every member");
}
