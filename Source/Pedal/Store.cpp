// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Store.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#if defined(_WIN32)
 #include <io.h>
#else
 #include <fcntl.h>
 #include <unistd.h>
#endif

namespace pedal
{

namespace
{
    constexpr const char* mark = "# saved ";

    bool slurp(const std::string& path, std::string& out)
    {
        std::ifstream in(path, std::ios::binary);
        if (! in) return false;
        std::ostringstream s;
        s << in.rdbuf();
        out = s.str();
        return true;
    }

    // a copy's text, if it is whole: its last line the check, and the check right
    bool whole(const std::string& all, std::string& text, unsigned& number)
    {
        if (all.size() < 2 || all.back() != '\n') return false;
        const size_t start = all.rfind('\n', all.size() - 2);
        const size_t at = start == std::string::npos ? 0 : start + 1;
        const std::string last = all.substr(at);
        if (last.rfind(mark, 0) != 0) return false;

        unsigned n = 0, sum = 0;
        char extra = 0;
        if (std::sscanf(last.c_str() + std::char_traits<char>::length(mark), "%u %x%c", &n, &sum, &extra) != 3
            || extra != '\n')
            return false;

        text = all.substr(0, at);
        if (Store::crc(text) != sum) return false;
        number = n;
        return true;
    }

    // to the card, not only to the system's memory: a file, or a folder's list of them
    void flush(const std::string& path, bool folder)
    {
       #if defined(_WIN32)
        (void) path; (void) folder;
       #else
        const int fd = ::open(path.c_str(), (folder ? O_RDONLY | O_DIRECTORY : O_WRONLY) | O_CLOEXEC);
        if (fd < 0) return;
        ::fsync(fd);
        ::close(fd);
       #endif
    }

    std::string folderOf(const std::string& path)
    {
        const size_t slash = path.find_last_of("/\\");
        return slash == std::string::npos ? "." : slash == 0 ? "/" : path.substr(0, slash);
    }
}

Store::Store(std::string f) : file(std::move(f))
{
    // settings.txt -> settings-1.txt and settings-2.txt
    const size_t slash = file.find_last_of("/\\");
    const size_t dot = file.rfind('.');
    const bool hasDot = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    const std::string stem = hasDot ? file.substr(0, dot) : file;
    const std::string ext = hasDot ? file.substr(dot) : "";
    copy[0] = stem + "-1" + ext;
    copy[1] = stem + "-2" + ext;
}

unsigned Store::crc(const std::string& text)
{
    unsigned c = 0xFFFFFFFFu;
    for (const unsigned char b : text)
    {
        c ^= b;
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

bool Store::read(std::string& text, std::string& said)
{
    newest = -1;
    number = 0;
    std::string found[2], all;
    unsigned n[2] {};
    bool ok[2] {}, there[2] {};
    for (int i = 0; i < 2; ++i)
    {
        there[i] = slurp(copy[i], all);
        ok[i] = there[i] && whole(all, found[i], n[i]);
    }

    if (ok[0] || ok[1])
    {
        newest = ok[0] && (! ok[1] || n[0] >= n[1]) ? 0 : 1;
        number = n[newest];
        text = found[newest];
        said = "settings from " + copy[newest];
        const int other = 1 - newest;
        if (there[other] && ! ok[other]) said += " (" + copy[other] + " was not whole, and is not used)";
        return true;
    }

    if (slurp(file, all))
    {
        text = all;
        said = "settings from " + file;
        if (there[0] || there[1]) said += " (neither copy was whole)";
        return true;
    }

    said = there[0] || there[1] ? "no whole settings in " + folderOf(file) + ": the defaults"
                                : "no settings yet in " + folderOf(file) + ": the defaults";
    return false;
}

bool Store::write(const std::string& text)
{
    const int to = newest < 0 ? 0 : 1 - newest;
    const unsigned next = number + 1;

    std::string body = text;
    if (! body.empty() && body.back() != '\n') body += '\n';
    char line[48];
    std::snprintf(line, sizeof line, "%s%u %08x\n", mark, next, crc(body));
    body += line;

    const std::string fresh = copy[to] + ".new";
    {
        std::ofstream out(fresh, std::ios::binary | std::ios::trunc);
        if (! out) return false;
        out << body;
        out.flush();
        if (! out) { out.close(); std::remove(fresh.c_str()); return false; }
    }
    flush(fresh, false);

   #if defined(_WIN32)
    std::remove(copy[to].c_str());   // Windows will not move a file over another
   #endif
    if (std::rename(fresh.c_str(), copy[to].c_str()) != 0)
    {
        std::remove(fresh.c_str());
        return false;
    }
    flush(folderOf(copy[to]), true);

    newest = to;
    number = next;
    return true;
}

} // namespace pedal
