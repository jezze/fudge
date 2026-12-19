#include <fudge.h>
#include <abi.h>
#include <compression.h>
#include <hash.h>
#include <image.h>
#include "html.h"
#include "css.h"
#include <font.h>
#include "font.h"
#include "layout.h"
#include "paint.h"
#include "svg.h"
#include "js.h"

#define URLSIZE                         512
#define SOURCESIZE                      0x100000
#define SETTLEROUNDS                    8
#define TYPESIZE                        128
#define HISTORY                         32
#define IMAGES                          2
#define NAMES                           16
#define NAMESIZE                        32
#define TITLESIZE                       80
#define ERRORSIZE                       128
#define REDIRECTS                       5
#define MAXBYTES                        0x2000000
#define PICTURES                        1024
#define HEAPSIZE                        0x1000000
#define PAGE_HTML                       0
#define PAGE_TEXT                       1
#define PAGE_OTHER                      2
#define PICTURE_PNG                     0
#define PICTURE_SVGFILE                 1
#define PICTURE_SVGINLINE               2
#define PICTURE_CANVAS                  3
#define COOKIES                         32
#define COOKIEHOST                      64
#define COOKIENAME                      64
#define COOKIEVALUE                     1024
#define COOKIESIZE                      2048
#define REFRESHDELAY                    5
#define AGENTSIZE                       128
#define PICTURECOLUMNS                  1280
#define PICTURESIZE                     0x8000
#define FORCEDLAYOUTS                   16

struct shrink
{

    unsigned int width;
    unsigned int height;
    unsigned int columns;
    unsigned int rows;
    unsigned int *row;
    unsigned int *sums;
    unsigned int *out;

};

struct image
{

    unsigned int target;
    unsigned int parent;
    unsigned int id;
    char name[NAMESIZE];

};

struct store
{

    struct html_document document;
    struct css_sheet sheet;
    struct css_style styles[HTML_NODES];
    struct layout layout;
    struct html_document svgdocument;
    struct jpeg jpeg;
    struct font_set fonts;
    char source[SOURCESIZE];

};

struct picturesource
{

    unsigned int hash;
    unsigned int kind;
    unsigned int node;
    unsigned int source;
    unsigned int length;

};

struct cookie
{

    char host[COOKIEHOST];
    char name[COOKIENAME];
    char value[COOKIEVALUE];

};

struct settings
{

    unsigned int javascript;
    unsigned int cookies;
    char useragent[AGENTSIZE];

};

struct loading
{

    unsigned int node;
    unsigned int shown;
    unsigned int pending;

};

struct request
{

    char *method;
    char *body;
    unsigned int count;
    char *type;

};

struct page
{

    unsigned int count;
    unsigned int kind;

};

static struct html_document *document;
static struct css_sheet *sheet;
static struct css_style *styles;
static struct layout *layout;
static struct js_engine *js;
static char starturl[MESSAGE_PATHSIZE];
static struct font_set *fonts;
static struct image images[IMAGES];
static struct image heap;
static struct image tables;
static struct image engine;
static struct layout_picture pictures[PICTURES];
static struct picturesource sources[PICTURES];
static struct html_document *svgdocument;
static struct loading loading;
static struct cookie cookies[COOKIES];
static unsigned int nextcookie;
static char cookieline[COOKIESIZE];
static char scripted[URLSIZE];
static struct request get = {"GET", 0, 0, ""};
static struct request post = {"POST", 0, 0, ""};
static char postbody[MESSAGE_SIZE];
static char posttype[TYPESIZE];
static unsigned int posting;
static unsigned int heapbase;
static unsigned int picturecount;
static unsigned int heapused;
static unsigned int styledcount;
static unsigned int styledchange;
static unsigned int laidcount;
static unsigned int laidchange;
static unsigned int forcedlayouts;
static struct png png;
static struct gif gif;
static struct jpeg *jpeg;
static unsigned int pngcount;
static unsigned int pngtarget;
static unsigned int pngid;
static char *source;
static char history[HISTORY][URLSIZE];
static char current[URLSIZE];
static char fetched[URLSIZE];
static char base[URLSIZE];
static char typed[URLSIZE];
static char error[ERRORSIZE];
static unsigned char styled[HTML_NODES / 8];
static unsigned int parsedtext[HTML_NODES];
static unsigned int parsedlength[HTML_NODES];
static unsigned int historycount;
static unsigned int historyindex;
static unsigned int shown;
static unsigned int shownwidth;
static unsigned int shownheight;
static unsigned int wm;
static unsigned int config;
static unsigned int viewwidth;
static unsigned int viewheight;
static unsigned int scrolly;
static unsigned int scrolled;
static unsigned int fetching;
static unsigned int httpstatus;
static unsigned int scheme = CSS_SCHEME_LIGHT;
static struct settings settings = {1, 1, "Mozilla/5.0 (fudge)"};
static char *fontpaths[FONT_FACES] = {
    "root:data/ttf/LiberationSans-Regular.ttf",
    "root:data/ttf/LiberationSans-Bold.ttf",
    "root:data/ttf/LiberationMono-Regular.ttf",
    "root:data/ttf/LiberationMono-Bold.ttf"
};
static char *home =
    "<html><head><title>Start</title><style>"
    "body{max-width:640px;margin:2em auto;padding:0 1em;color:#222;background:#f6f6f2}"
    "h1{color:#335;border-bottom:2px solid #99b;padding-bottom:4px}"
    "code{background:#e4e4dc;padding:0 3px}"
    "@media (prefers-color-scheme: dark){body{color:#dde2de;background:#151816}h1{color:#9fd3a8;border-color:#3d5e45}code{background:#262b28}a{color:#8cc4ff}}"
    "</style></head><body>"
    "<h1>Browser</h1>"
    "<p>Type an address in the bar above and press Enter. Addresses can be files, such as <code>root:data/html/index.html</code>, or pages over <code>http://</code> and <code>https://</code>.</p>"
    "<ul><li><a href=\"initrd:data/help.txt\">initrd:data/help.txt</a></li><li><a href=\"root:data/html/index.html\">root:data/html/index.html</a> (needs the root disk)</li></ul>"
    "<p>HTML, CSS, PNG images and simple JavaScript are supported.</p>"
    "</body></html>";

static char lower(char c)
{

    return (c >= 'A' && c <= 'Z') ? c + 32 : c;

}

static unsigned int matchprefix(char *text, unsigned int length, char *prefix)
{

    unsigned int count = cstring_length(prefix);
    unsigned int i;

    if (length < count)
        return 0;

    for (i = 0; i < count; i++)
    {

        if (lower(text[i]) != prefix[i])
            return 0;

    }

    return 1;

}

static unsigned int matchsuffix(char *text, char *suffix)
{

    unsigned int length = cstring_length(text);
    unsigned int count = cstring_length(suffix);

    return length >= count && matchprefix(text + length - count, count, suffix);

}

static void copystring(char *out, unsigned int size, char *in, unsigned int length)
{

    if (length >= size)
        length = size - 1;

    buffer_write(out, size, in, length, 0);

    out[length] = '\0';

}

static void moveback(char *data, unsigned int offset, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        data[i] = data[offset + i];

}

static unsigned int issafe(char *url)
{

    unsigned int i;

    for (i = 0; url[i]; i++)
    {

        if (url[i] == '"' || url[i] == '\\' || (unsigned char)url[i] < 0x20)
            return 0;

    }

    return 1;

}

static unsigned int findscheme(char *url)
{

    unsigned int i;

    for (i = 0; url[i] && url[i] != '/' && url[i] != '?' && url[i] != '#'; i++)
    {

        if (url[i] == ':')
            return (url[i + 1] == '/' && url[i + 2] == '/') ? i : 0;

    }

    return 0;

}

static unsigned int findservice(char *url)
{

    unsigned int i;

    for (i = 0; url[i] && url[i] != '/'; i++)
    {

        if (url[i] == ':')
            return i + 1;

    }

    return 0;

}

static unsigned int originlength(char *url)
{

    unsigned int scheme = findscheme(url);
    unsigned int i;

    if (!scheme)
        return 0;

    for (i = scheme + 3; url[i] && url[i] != '/' && url[i] != '?' && url[i] != '#'; i++);

    return i;

}

static void normalize(char *url, unsigned int start)
{

    unsigned int read = start;
    unsigned int write = start;

    while (url[read] && url[read] != '?')
    {

        if (url[read] == '/' && url[read + 1] == '.' && (url[read + 2] == '/' || url[read + 2] == '\0' || url[read + 2] == '?'))
        {

            read += 2;

            continue;

        }

        if (url[read] == '/' && url[read + 1] == '.' && url[read + 2] == '.' && (url[read + 3] == '/' || url[read + 3] == '\0' || url[read + 3] == '?'))
        {

            while (write > start && url[write - 1] != '/')
                write--;

            if (write > start)
                write--;

            while (write > start && url[write - 1] != '/')
                write--;

            if (write > start)
                write--;

            read += 3;

            continue;

        }

        url[write++] = url[read++];

    }

    while (url[read])
        url[write++] = url[read++];

    url[write] = '\0';

}

static unsigned int resolve(char *out, unsigned int size, char *from, char *href)
{

    unsigned int length = cstring_length(href);
    unsigned int origin;
    unsigned int fragment;
    char link[URLSIZE];

    while (length && (href[0] == ' ' || href[0] == '\n' || href[0] == '\t'))
    {

        href++;
        length--;

    }

    fragment = buffer_findbyte(href, length, '#');

    if (!fragment || matchprefix(href, length, "javascript:") || matchprefix(href, length, "mailto:"))
        return 0;

    copystring(link, URLSIZE, href, fragment);

    if (findscheme(link))
    {

        copystring(out, size, link, cstring_length(link));

        return 1;

    }

    if (link[0] == '/' && link[1] == '/')
    {

        unsigned int scheme = findscheme(from);

        if (scheme)
            cstring_write_fmt(out, size, 0, "%w:%s\\0", from, &scheme, link);
        else
            cstring_write_fmt(out, size, 0, "http:%s\\0", link);

        return 1;

    }

    origin = originlength(from);

    if (origin)
    {

        if (link[0] == '/')
            cstring_write_fmt(out, size, 0, "%w%s\\0", from, &origin, link);
        else if (link[0] == '?')
            cstring_write_fmt(out, size, 0, "%w%s\\0", from, &origin, link);
        else
        {

            unsigned int directory = fs_dirlength(from);

            if (directory <= origin)
                cstring_write_fmt(out, size, 0, "%w/%s\\0", from, &origin, link);
            else
                cstring_write_fmt(out, size, 0, "%w%s\\0", from, &directory, link);

        }

        out[size - 1] = '\0';

        normalize(out, origin);

        return 1;

    }

    if (findservice(link))
    {

        copystring(out, size, link, cstring_length(link));

        return 1;

    }

    if (findservice(from))
    {

        char directory[URLSIZE];

        copystring(directory, URLSIZE, from, fs_dirlength(from));

        return fs_absolute(out, size, directory, link) != 0;

    }

    return 0;

}

static unsigned int findheaderend(char *data, unsigned int count)
{

    unsigned int i;

    for (i = 0; i + 3 < count; i++)
    {

        if (data[i] == '\r' && data[i + 1] == '\n' && data[i + 2] == '\r' && data[i + 3] == '\n')
            return i + 4;

    }

    return 0;

}

static char *findheader(char *data, unsigned int end, char *name)
{

    unsigned int length = cstring_length(name);
    unsigned int i;

    for (i = 0; i + length < end; i++)
    {

        if ((i == 0 || data[i - 1] == '\n') && matchprefix(data + i, end - i, name) && data[i + length] == ':')
        {

            i += length + 1;

            while (i < end && data[i] == ' ')
                i++;

            return data + i;

        }

    }

    return 0;

}

static unsigned int headerlength(char *value)
{

    unsigned int length = 0;

    while (value[length] && value[length] != '\r' && value[length] != '\n')
        length++;

    return length;

}

static unsigned int hexvalue(char c)
{

    c = lower(c);

    if (c >= '0' && c <= '9')
        return c - '0';

    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;

    return 16;

}

static unsigned int dechunk(char *data, unsigned int count)
{

    unsigned int read = 0;
    unsigned int write = 0;

    while (read < count)
    {

        unsigned int size = 0;
        unsigned int i;

        while (read < count && hexvalue(data[read]) < 16)
            size = size * 16 + hexvalue(data[read++]);

        while (read < count && data[read] != '\n')
            read++;

        read++;

        if (!size || read >= count)
            break;

        if (size > count - read)
            size = count - read;

        for (i = 0; i < size; i++)
            data[write++] = data[read++];

        read += 2;

    }

    return write;

}

static void hostof(char *out, unsigned int size, char *url)
{

    unsigned int scheme = findscheme(url);
    unsigned int start = (scheme) ? scheme + 3 : 0;
    unsigned int end = originlength(url);
    unsigned int i;

    for (i = start; i < end; i++)
    {

        if (url[i] == '@')
            start = i + 1;

    }

    for (i = start; i < end && url[i] != ':'; i++);

    copystring(out, size, url + start, i - start);

}

static unsigned int matchhost(char *domain, char *host)
{

    unsigned int domainlength = cstring_length(domain);
    unsigned int hostlength = cstring_length(host);

    if (!domainlength || domainlength > hostlength || !buffer_match(host + hostlength - domainlength, domain, domainlength))
        return 0;

    return domainlength == hostlength || host[hostlength - domainlength - 1] == '.';

}

static void storecookie(char *host, char *text, unsigned int length)
{

    unsigned int end = buffer_findbyte(text, length, ';');
    unsigned int equals = buffer_findbyte(text, end, '=');
    unsigned int remove = equals + 1 == end;
    struct cookie *cookie = 0;
    char domain[COOKIEHOST];
    unsigned int i;

    if (!settings.cookies)
        return;

    if (!equals || equals >= end || equals >= COOKIENAME || end - equals - 1 >= COOKIEVALUE || buffer_findbyte(text, length, '"') < length)
        return;

    copystring(domain, COOKIEHOST, host, cstring_length(host));

    for (i = end; i < length; i++)
    {

        unsigned int start;
        unsigned int stop;

        if (text[i] != ';')
            continue;

        for (start = i + 1; start < length && text[start] == ' '; start++);
        for (stop = start; stop < length && text[stop] != ';'; stop++);

        if (matchprefix(text + start, stop - start, "domain=") && stop - start > 7)
        {

            char *name = text + start + 7 + (text[start + 7] == '.');

            copystring(domain, COOKIEHOST, name, text + stop - name);

            if (!matchhost(domain, host))
                return;

        }

        if (matchprefix(text + start, stop - start, "max-age=0") || matchprefix(text + start, stop - start, "max-age=-"))
            remove = 1;

        if (matchprefix(text + start, stop - start, "expires="))
        {

            unsigned int j;

            for (j = start; j + 4 <= stop; j++)
            {

                if (buffer_match(text + j, "1970", 4))
                    remove = 1;

            }

        }

    }

    for (i = 0; i < COOKIES; i++)
    {

        if (cookies[i].name[0] && cstring_match(cookies[i].host, domain) && cstring_length(cookies[i].name) == equals && buffer_match(cookies[i].name, text, equals))
            cookie = &cookies[i];

    }

    if (remove)
    {

        if (cookie)
            cookie->name[0] = '\0';

        return;

    }

    for (i = 0; !cookie && i < COOKIES; i++)
    {

        if (!cookies[i].name[0])
            cookie = &cookies[i];

    }

    if (!cookie)
    {

        cookie = &cookies[nextcookie];
        nextcookie = (nextcookie + 1) % COOKIES;

    }

    copystring(cookie->host, COOKIEHOST, domain, cstring_length(domain));
    copystring(cookie->name, COOKIENAME, text, equals);
    copystring(cookie->value, COOKIEVALUE, text + equals + 1, end - equals - 1);

}

static unsigned int writecookies(char *out, unsigned int size, char *url)
{

    unsigned int count = 0;
    char host[COOKIEHOST];
    unsigned int i;

    hostof(host, COOKIEHOST, url);

    for (i = 0; i < COOKIES; i++)
    {

        if (settings.cookies && cookies[i].name[0] && matchhost(cookies[i].host, host))
            count += cstring_write_fmt(out, size, count, (count) ? "; %s=%s" : "%s=%s", cookies[i].name, cookies[i].value);

    }

    out[(count < size) ? count : size - 1] = '\0';

    return count;

}

static void savecookies(char *url, char *data, unsigned int end)
{

    char *value = findheader(data, end, "set-cookie");
    char host[COOKIEHOST];

    hostof(host, COOKIEHOST, url);

    while (value)
    {

        unsigned int length = headerlength(value);

        storecookie(host, value, length);

        value = findheader(value + length, end - (value + length - data), "set-cookie");

    }

}

static void seterror(char *text)
{

    cstring_write_fmt(error, ERRORSIZE, 0, "%s\\0", text);

    error[ERRORSIZE - 1] = '\0';

}

static unsigned int setpage(struct page *result, unsigned int count, unsigned int kind)
{

    result->count = count;
    result->kind = kind;

    return count;

}

static unsigned int loadfile(char *url, struct page *result)
{

    unsigned int count = fs_read_path(url, source, SOURCESIZE);

    if (!count)
    {

        seterror("The file could not be opened.");

        return setpage(result, 0, 0);

    }

    if (matchsuffix(url, ".html") || matchsuffix(url, ".htm"))
        return setpage(result, count, PAGE_HTML);

    if (matchsuffix(url, ".png") || matchsuffix(url, ".jpg") || matchsuffix(url, ".jpeg") || matchsuffix(url, ".gif"))
        return setpage(result, count, PAGE_OTHER);

    return setpage(result, count, (buffer_findbyte(source, count, '\0') < count) ? PAGE_OTHER : PAGE_TEXT);

}

static unsigned int loadhttp(char *url, struct request *request, struct page *result)
{

    char location[URLSIZE];
    unsigned int redirects;

    for (redirects = 0; redirects < REDIRECTS; redirects++)
    {

        unsigned int count;
        unsigned int end;
        unsigned int status;
        char *type;
        char *encoding;
        char *redirect;
        unsigned int kind;
        unsigned int chunked;

        writecookies(cookieline, COOKIESIZE, url);

        fetching = 1;

        if (cstring_match(request->method, "GET"))
            count = system_feed(0, 0, source, SOURCESIZE, "webc -url \"%s\" -cookie \"%s\" -agent \"%s\"", url, cookieline, settings.useragent);
        else
            count = system_feed(request->body, request->count, source, SOURCESIZE, "webc -url \"%s\" -cookie \"%s\" -agent \"%s\" -method %s -type \"%s\"", url, cookieline, settings.useragent, request->method, request->type);

        fetching = 0;
        end = findheaderend(source, count);
        status = (end > 12 && matchprefix(source, count, "http/")) ? cstring_read_value(source + 9, 3, 10) : 0;

        if (!count)
        {

            seterror((findscheme(url) == 5) ? "The host could not be reached, or its certificate could not be verified." : "The host could not be reached.");

            return setpage(result, 0, 0);

        }

        if (!end || !status)
        {

            seterror("The server sent something that is not HTTP.");

            return setpage(result, 0, 0);

        }

        savecookies(url, source, end);

        redirect = findheader(source, end, "location");

        if (status >= 300 && status < 400 && status != 304)
        {

            char link[URLSIZE];
            char next[URLSIZE];

            if (!redirect)
            {

                seterror("The server redirected without saying where to.");

                return setpage(result, 0, 0);

            }

            copystring(link, URLSIZE, redirect, headerlength(redirect));

            if (!resolve(next, URLSIZE, url, link) || !issafe(next))
            {

                seterror("The server redirected to an address that can not be used.");

                return setpage(result, 0, 0);

            }

            copystring(fetched, URLSIZE, next, cstring_length(next));

            if (!matchprefix(next, cstring_length(next), "http://") && !matchprefix(next, cstring_length(next), "https://"))
            {

                seterror("The page has moved to an address that is not http:// or https://.");

                return setpage(result, 0, 0);

            }

            copystring(location, URLSIZE, next, cstring_length(next));

            if (status != 307 && status != 308)
                request = &get;

            url = location;

            continue;

        }

        type = findheader(source, end, "content-type");
        encoding = findheader(source, end, "transfer-encoding");
        chunked = encoding && matchprefix(encoding, headerlength(encoding), "chunked");
        kind = PAGE_HTML;

        if (type && !(matchprefix(type, headerlength(type), "text/html") || matchprefix(type, headerlength(type), "application/xhtml")))
            kind = (matchprefix(type, headerlength(type), "text/")) ? PAGE_TEXT : PAGE_OTHER;

        count -= end;

        moveback(source, end, count);

        if (chunked)
            count = dechunk(source, count);

        httpstatus = status;

        return setpage(result, count, kind);

    }

    seterror("The page redirects too many times.");

    return setpage(result, 0, 0);

}

static unsigned int fetchpage(char *url, struct request *request, struct page *result)
{

    unsigned int scheme = findscheme(url);

    error[0] = '\0';
    httpstatus = 200;

    copystring(fetched, URLSIZE, url, cstring_length(url));

    if (matchprefix(url, cstring_length(url), "about:"))
    {

        unsigned int count = cstring_length(home);

        buffer_copy(source, home, count);

        return setpage(result, count, 0);

    }

    if (scheme)
    {

        if ((scheme == 4 && matchprefix(url, scheme, "http")) || (scheme == 5 && matchprefix(url, scheme, "https")))
            return loadhttp(url, request, result);

        seterror("Only http:// and https:// addresses and files are supported.");

        return setpage(result, 0, 0);

    }

    return loadfile(url, result);

}

static unsigned int load(char *url, struct page *result)
{

    return fetchpage(url, &get, result);

}

static void sanitize(char *out, unsigned int size, char *in, unsigned int length)
{

    unsigned int count = 0;
    unsigned int space = 0;
    unsigned int i;

    for (i = 0; i < length && count < size - 1; i++)
    {

        char c = in[i];

        if (c == ' ' || c == '\n' || c == '\t' || c == '\r')
        {

            space = count > 0;

            continue;

        }

        if (space && count < size - 2)
            out[count++] = ' ';

        space = 0;
        out[count++] = (c == '"' || c == '\\') ? '\'' : c;

    }

    out[count] = '\0';

}

static void showerror(char *url)
{

    unsigned int count = cstring_write_fmt(source, SOURCESIZE, 0, "<html><head><title>Error</title></head><body><h1>Could not load page</h1><p>%s</p><p>Address: <code>", error);
    unsigned int i;

    for (i = 0; url[i] && count < SOURCESIZE - 64; i++)
    {

        if (url[i] == '<')
            count += cstring_write(source, SOURCESIZE, "&lt;", count);
        else if (url[i] == '&')
            count += cstring_write(source, SOURCESIZE, "&amp;", count);
        else
            source[count++] = url[i];

    }

    count += cstring_write(source, SOURCESIZE, "</code></p></body></html>", count);

    html_parse(document, source, count);

}

static unsigned int isstyled(unsigned int node)
{

    return styled[node / 8] & (1 << (node % 8));

}

static unsigned int loadstyletext(unsigned int node, unsigned int text)
{

    struct html_node *child = &document->nodes[text];
    char *source = html_getstring(document, child->text);
    unsigned int start = 0;

    if (isstyled(text) && parsedtext[text] == child->text && parsedlength[text] == child->length)
        return 0;

    if (isstyled(text) && child->length > parsedlength[text] && buffer_match(source, html_getstring(document, parsedtext[text]), parsedlength[text]))
        start = parsedlength[text];

    styled[text / 8] |= 1 << (text % 8);
    parsedtext[text] = child->text;
    parsedlength[text] = child->length;

    css_setbase(sheet, 0);
    css_setscope(sheet, html_treehost(document, node));
    css_parse(sheet, html_getattribute(document, node, "media"), source + start, child->length - start, CSS_ORIGIN_AUTHOR);
    css_setscope(sheet, 0);

    return 1;

}

static unsigned int loadstyle(unsigned int node)
{

    struct html_node *element = &document->nodes[node];

    styled[node / 8] |= 1 << (node % 8);

    if (element->tag == HTML_TAG_STYLE)
    {

        unsigned int added = 0;
        unsigned int child;

        for (child = element->first; child; child = document->nodes[child].next)
        {

            if (document->nodes[child].type == HTML_NODE_TEXT)
                added += loadstyletext(node, child);

        }

        return added;

    }

    if (element->tag == HTML_TAG_LINK)
    {

        char *rel = html_getattribute(document, node, "rel");
        char *href = html_getattribute(document, node, "href");
        char *media = html_getattribute(document, node, "media");
        char url[URLSIZE];

        if (rel && href && cstring_match_substring(rel, "stylesheet") && !cstring_match_substring(rel, "alternate") && css_matchmedia(media) && resolve(url, URLSIZE, base, href) && issafe(url))
        {

            struct page sheetpage;

            if (load(url, &sheetpage))
            {

                css_setbase(sheet, url);
                css_setscope(sheet, html_treehost(document, node));
                css_parse(sheet, media, source, sheetpage.count, CSS_ORIGIN_AUTHOR);
                css_setscope(sheet, 0);
                css_setbase(sheet, 0);

            }

            return 1;

        }

    }

    return 0;

}

static void loadstyles(void)
{

    unsigned int node;

    css_reset(sheet);
    buffer_clear(styled, HTML_NODES / 8);
    copystring(base, URLSIZE, current, cstring_length(current));

    for (node = 1; node < document->nodecount; node++)
    {

        struct html_node *element = &document->nodes[node];

        loadstyle(node);

        if (element->type == HTML_NODE_ELEMENT && cstring_match(html_getstring(document, element->name), "base"))
        {

            char *href = html_getattribute(document, node, "href");
            char url[URLSIZE];

            if (href && resolve(url, URLSIZE, current, href))
                copystring(base, URLSIZE, url, cstring_length(url));

        }

    }

}

static unsigned int createimage(struct image *image, unsigned int first)
{

    unsigned int i;

    image->target = fs_auth("mem:");
    image->parent = (image->target) ? fs_walk(image->target, 0, "mem:") : 0;
    image->id = 0;

    for (i = first; i < NAMES && image->parent && !image->id; i++)
    {

        cstring_write_fmt(image->name, NAMESIZE, 0, "browser%u\\0", &i);

        image->id = fs_create(image->target, image->parent, RECORD_TYPE_NORMAL, image->name, cstring_length(image->name));

    }

    return i;

}

static void removeimage(struct image *image)
{

    if (image->id)
        fs_remove(image->target, image->parent, image->id);

}

static unsigned int readpicture(void *buffer, unsigned int count, unsigned int offset)
{

    if (pngid)
        return fs_read_full(pngtarget, pngid, buffer, count, offset);

    if (offset >= pngcount)
        return 0;

    if (count > pngcount - offset)
        count = pngcount - offset;

    buffer_copy(buffer, source + offset, count);

    return count;

}

static unsigned int readpng(struct png *png, void *buffer, unsigned int count, unsigned int offset)
{

    return readpicture(buffer, count, offset);

}

static unsigned int readjpeg(struct jpeg *jpeg, void *buffer, unsigned int count, unsigned int offset)
{

    return readpicture(buffer, count, offset);

}

static unsigned int readgif(struct gif *gif, void *buffer, unsigned int count, unsigned int offset)
{

    return readpicture(buffer, count, offset);

}

static unsigned int isgif(void)
{

    unsigned char magic[4];

    return readpicture(magic, 4, 0) == 4 && buffer_match(magic, "GIF8", 4);

}

static unsigned int isjpeg(void)
{

    unsigned char magic[3];

    return readpicture(magic, 3, 0) == 3 && magic[0] == 0xFF && magic[1] == 0xD8 && magic[2] == 0xFF;

}

static unsigned int readpicturerow(unsigned int jpg, unsigned int *row)
{

    return (jpg) ? jpeg_readrow(jpeg, row) : png_readrow(&png, row);

}

static unsigned int shrinkpicture(struct shrink *shrink, unsigned int jpg)
{

    unsigned int r;

    for (r = 0; r < shrink->rows; r++)
    {

        unsigned int y0 = r * shrink->height / shrink->rows;
        unsigned int y1 = (r + 1) * shrink->height / shrink->rows;
        unsigned int *out = shrink->out + r * shrink->columns;
        unsigned int c;
        unsigned int y;

        for (c = 0; c < shrink->columns * 4; c++)
            shrink->sums[c] = 0;

        for (y = y0; y < y1; y++)
        {

            if (!readpicturerow(jpg, shrink->row))
                return 0;

            for (c = 0; c < shrink->columns; c++)
            {

                unsigned int x1 = (c + 1) * shrink->width / shrink->columns;
                unsigned int *sums = shrink->sums + c * 4;
                unsigned int x;

                for (x = c * shrink->width / shrink->columns; x < x1; x++)
                {

                    unsigned int color = shrink->row[x];

                    sums[0] += color >> 24;
                    sums[1] += (color >> 16) & 0xFF;
                    sums[2] += (color >> 8) & 0xFF;
                    sums[3] += color & 0xFF;

                }

            }

        }

        for (c = 0; c < shrink->columns; c++)
        {

            unsigned int *sums = shrink->sums + c * 4;
            unsigned int count = (y1 - y0) * ((c + 1) * shrink->width / shrink->columns - c * shrink->width / shrink->columns);

            out[c] = (sums[0] / count) << 24 | (sums[1] / count) << 16 | (sums[2] / count) << 8 | sums[3] / count;

        }

    }

    return 1;

}

static unsigned int decodepicture(struct layout_picture *picture)
{

    unsigned int jpg = isjpeg();
    unsigned int gifs = isgif();
    unsigned int budget = (heapused < HEAPSIZE - PAINT_SCRATCH * 4) ? HEAPSIZE - PAINT_SCRATCH * 4 - heapused : 0;
    struct shrink shrink;
    unsigned int size;
    unsigned int work;
    unsigned int extra;
    unsigned char zero = 0;
    unsigned int *pixels;
    unsigned int y;

    if (!heap.id || !((gifs) ? gif_open(&gif, readgif) : (jpg) ? jpeg_open(jpeg, readjpeg) : png_open(&png, readpng)))
        return 0;

    shrink.width = (gifs) ? gif.width : (jpg) ? jpeg->width : png.width;
    shrink.height = (gifs) ? gif.height : (jpg) ? jpeg->height : png.height;

    if (!shrink.width || !shrink.height || shrink.width > PICTURESIZE || shrink.height > PICTURESIZE)
        return 0;

    extra = (jpg) ? jpeg->needed : 0;
    shrink.columns = (gifs || shrink.width < PICTURECOLUMNS) ? shrink.width : PICTURECOLUMNS;

    do
    {

        shrink.rows = shrink.height * shrink.columns / shrink.width;
        shrink.rows = (shrink.rows) ? shrink.rows : 1;
        size = shrink.columns * shrink.rows * 4;
        work = (shrink.columns == shrink.width && shrink.rows == shrink.height) ? 0 : shrink.width * 4 + shrink.columns * 16;

        if (size <= budget && work <= budget - size && extra <= budget - size - work)
            break;

        shrink.columns = shrink.columns * 3 / 4;

    } while (!gifs && shrink.columns);

    if (!shrink.columns || size > budget || work > budget - size || extra > budget - size - work)
        return 0;

    if (fs_write(heap.target, heap.id, &zero, 1, heapused + size + work + extra - 1) != 1)
        return 0;

    pixels = fs_mmap(heap.target, heap.id, 0);

    if (!pixels)
        return 0;

    shrink.out = pixels + heapused / 4;
    shrink.row = shrink.out + size / 4;
    shrink.sums = shrink.row + shrink.width;

    if (extra)
        jpeg_decode(jpeg, (short *)(shrink.out + (size + work) / 4));

    if (gifs)
        y = (gif_decode(&gif, shrink.out)) ? shrink.height : 0;
    else if (work)
        y = (shrinkpicture(&shrink, jpg)) ? shrink.height : 0;
    else
    {

        for (y = 0; y < shrink.height; y++)
        {

            if (!readpicturerow(jpg, shrink.out + y * shrink.width))
                break;

        }

    }

    fs_munmap(heap.target, heap.id);

    if (y < shrink.height)
        return 0;

    picture->width = shrink.width;
    picture->height = shrink.height;
    picture->ratiowidth = shrink.width;
    picture->ratioheight = shrink.height;
    picture->columns = shrink.columns;
    picture->rows = shrink.rows;
    picture->offset = heapused;
    heapused += size;

    return 1;

}

static unsigned int issvg(char *data, unsigned int count)
{

    unsigned int i;

    for (i = 0; i + 4 < count && i < 0x400; i++)
    {

        if (buffer_match(data + i, "<svg", 4))
            return 1;

    }

    return 0;

}

static void setsvgpicture(struct layout_picture *picture, struct svg_size *size)
{

    picture->width = size->width;
    picture->height = size->height;
    picture->ratiowidth = size->ratiowidth;
    picture->ratioheight = size->ratioheight;
    picture->offset = 0;
    picture->columns = 0;
    picture->rows = 0;

}

static unsigned int storesvg(struct layout_picture *picture, struct picturesource *info, unsigned int count)
{

    unsigned char zero = 0;
    struct svg_size size;
    unsigned int root;
    char *data;

    html_parse(svgdocument, source, count);

    root = svg_findroot(svgdocument);

    if (!root || !heap.id || heapused + count + 4 > HEAPSIZE)
        return 0;

    if (fs_write(heap.target, heap.id, &zero, 1, heapused + count - 1) != 1)
        return 0;

    data = fs_mmap(heap.target, heap.id, 0);

    if (!data)
        return 0;

    buffer_copy(data + heapused, source, count);
    fs_munmap(heap.target, heap.id);

    size = svg_measure(svgdocument, root, 16);

    setsvgpicture(picture, &size);

    info->kind = PICTURE_SVGFILE;
    info->source = heapused;
    info->length = count;
    heapused = (heapused + count + 3) & ~3;

    return 1;

}

static unsigned int readdata(char *url)
{

    unsigned int length = cstring_length(url);
    unsigned int comma = buffer_findbyte(url, length, ',');
    unsigned int count = 0;
    unsigned int i;

    if (comma >= length)
        return 0;

    if (comma >= 12 && buffer_match(url + comma - 7, ";base64", 7))
        return (length - comma - 1 < SOURCESIZE / 4 * 3) ? base64_decode((unsigned char *)url + comma + 1, length - comma - 1, (unsigned char *)source) : 0;

    for (i = comma + 1; i < length && count < SOURCESIZE; i++)
    {

        if (url[i] == '%' && i + 2 < length && hexvalue(url[i + 1]) < 16 && hexvalue(url[i + 2]) < 16)
        {

            source[count++] = hexvalue(url[i + 1]) * 16 + hexvalue(url[i + 2]);
            i += 2;

        }

        else
        {

            source[count++] = url[i];

        }

    }

    return count;

}

static unsigned int loadpicture(char *url)
{

    unsigned int hash = djb_hash(cstring_length(url), url);
    struct page loaded;
    unsigned int i;

    for (i = 0; i < picturecount; i++)
    {

        if (sources[i].kind != PICTURE_SVGINLINE && sources[i].kind != PICTURE_CANVAS && sources[i].hash == hash)
            return i + 1;

    }

    if (picturecount >= PICTURES)
        return 0;

    if (buffer_match(url, "data:", 5))
    {

        pngcount = readdata(url);
        pngid = 0;

    }

    else if (findscheme(url))
    {

        pngcount = load(url, &loaded);
        pngid = 0;

    }

    else
    {

        pngtarget = fs_auth(url);
        pngid = (pngtarget) ? fs_walk(pngtarget, 0, url) : 0;
        pngcount = (pngid) ? fs_read_full(pngtarget, pngid, source, SOURCESIZE, 0) : 0;

        if (pngcount < SOURCESIZE)
            pngid = 0;

    }

    if (!pngcount)
        return 0;

    sources[picturecount].hash = hash;
    sources[picturecount].kind = PICTURE_PNG;

    if (!pngid && issvg(source, pngcount))
    {

        if (!storesvg(&pictures[picturecount], &sources[picturecount], pngcount))
            return 0;

    }

    else if (!decodepicture(&pictures[picturecount]))
    {

        return 0;

    }

    picturecount++;

    return picturecount;

}

static unsigned int insvg(unsigned int node)
{

    for (node = document->nodes[node].parent; node; node = document->nodes[node].parent)
    {

        if (document->nodes[node].tag == HTML_TAG_SVG)
            return 1;

    }

    return 0;

}

static unsigned int canvassize(unsigned int node, char *name, unsigned int fallback)
{

    char *text = html_getattribute(document, node, name);

    return (text && cstring_isdigit(text[0])) ? cstring_read_value(text, cstring_length(text), 10) : fallback;

}

static unsigned int addcanvas(unsigned int node)
{

    struct svg_size size;

    if (picturecount >= PICTURES)
        return 0;

    size.width = canvassize(node, "width", 300);
    size.height = canvassize(node, "height", 150);
    size.ratiowidth = size.width;
    size.ratioheight = size.height;

    setsvgpicture(&pictures[picturecount], &size);

    sources[picturecount].hash = 0;
    sources[picturecount].kind = PICTURE_CANVAS;
    sources[picturecount].node = node;
    picturecount++;

    return picturecount;

}

static unsigned int addinlinesvg(unsigned int node)
{

    struct svg_size size;

    if (picturecount >= PICTURES || insvg(node))
        return 0;

    size = svg_measure(document, node, 16);

    setsvgpicture(&pictures[picturecount], &size);

    sources[picturecount].hash = 0;
    sources[picturecount].kind = PICTURE_SVGINLINE;
    sources[picturecount].node = node;
    picturecount++;

    return picturecount;

}

static unsigned int loadbackground(unsigned int node)
{

    char *address = css_backgroundurl(sheet, &styles[node]);
    char *relative = css_backgroundbase(sheet, &styles[node]);
    char url[URLSIZE];

    if (!address)
        return 0;

    if (buffer_match(address, "data:", 5))
        return loadpicture(address);

    return (resolve(url, URLSIZE, (relative) ? relative : base, address) && issafe(url)) ? loadpicture(url) : 0;

}

static unsigned int loadmask(unsigned int node)
{

    char *address = css_maskurl(sheet, &styles[node]);
    char *relative = css_maskbase(sheet, &styles[node]);
    char url[URLSIZE];

    if (!address || address[0] == '#')
        return 0;

    if (buffer_match(address, "data:", 5))
        return loadpicture(address);

    return (resolve(url, URLSIZE, (relative) ? relative : base, address) && issafe(url)) ? loadpicture(url) : 0;

}

static void addpictures(void)
{

    unsigned int node;

    picturecount = 0;
    heapused = 0;
    heapbase = 0;

    buffer_clear(layout->picture, sizeof (unsigned short) * HTML_NODES);
    buffer_clear(layout->background, sizeof (unsigned short) * HTML_NODES);
    buffer_clear(layout->mask, sizeof (unsigned short) * HTML_NODES);

    for (node = 1; node < document->nodecount; node++)
    {

        if (document->nodes[node].tag == HTML_TAG_SVG)
            layout->picture[node] = addinlinesvg(node);
        else if (document->nodes[node].tag == HTML_TAG_CANVAS)
            layout->picture[node] = addcanvas(node);

    }

    css_compute(sheet, document, styles, viewwidth, viewheight, scheme);

    loading.node = 1;
    loading.shown = picturecount;
    loading.pending = 0;

}

static unsigned int placesvg(struct layout_picture *picture, unsigned int node, unsigned int needed)
{

    struct paint_area area;
    unsigned int size;

    if (!paint_getfitted(layout, node, &area) || area.w > 4096 || area.h > 4096)
        return needed;

    size = (unsigned int)area.w * (unsigned int)area.h * 4;

    if (needed + size > HEAPSIZE)
        return needed;

    picture->offset = needed;
    picture->columns = area.w;
    picture->rows = area.h;

    return needed + size;

}

static unsigned int placetile(struct layout_picture *picture, unsigned int node, unsigned int needed, unsigned int mask)
{

    struct paint_area tile;
    unsigned int size;
    unsigned int found = (mask) ? paint_getmasktile(layout, node, &tile) : paint_gettile(layout, node, &tile);

    if (!found || tile.w > 4096 || tile.h > 4096)
        return needed;

    size = (unsigned int)tile.w * (unsigned int)tile.h * 4;

    if (needed + size > HEAPSIZE)
        return needed;

    picture->offset = needed;
    picture->columns = tile.w;
    picture->rows = tile.h;

    return needed + size;

}

static void rasterize(void)
{

    unsigned int needed = heapbase;
    unsigned char zero = 0;
    unsigned int *pixels;
    unsigned int node;
    unsigned int i;

    for (i = 0; i < picturecount; i++)
    {

        if (sources[i].kind != PICTURE_PNG)
            pictures[i].columns = 0;

    }

    for (node = 1; node < document->nodecount; node++)
    {

        unsigned int index = layout->picture[node];

        if (index && sources[index - 1].kind != PICTURE_PNG && !pictures[index - 1].columns)
            needed = placesvg(&pictures[index - 1], node, needed);

        index = layout->background[node];

        if (index && sources[index - 1].kind == PICTURE_SVGFILE && !pictures[index - 1].columns)
            needed = placetile(&pictures[index - 1], node, needed, 0);

        index = layout->mask[node];

        if (index && sources[index - 1].kind == PICTURE_SVGFILE && !pictures[index - 1].columns)
            needed = placetile(&pictures[index - 1], node, needed, 1);

    }

    heapused = needed;

    if (needed == heapbase)
        return;

    pixels = (fs_write(heap.target, heap.id, &zero, 1, needed - 1) == 1) ? fs_mmap(heap.target, heap.id, 0) : 0;

    for (i = 0; i < picturecount; i++)
    {

        struct layout_picture *picture = &pictures[i];
        struct svg_canvas canvas;

        if (sources[i].kind == PICTURE_PNG || !picture->columns)
            continue;

        if (!pixels)
        {

            picture->columns = 0;

            continue;

        }

        canvas.pixels = pixels + picture->offset / 4;
        canvas.width = picture->columns;
        canvas.height = picture->rows;

        buffer_clear(canvas.pixels, canvas.width * canvas.height * 4);

        if (sources[i].kind == PICTURE_SVGFILE)
        {

            html_parse(svgdocument, (char *)pixels + sources[i].source, sources[i].length);
            svg_render(&canvas, svgdocument, 0, svg_findroot(svgdocument), 0xFF000000, 0);

        }

        else if (sources[i].kind == PICTURE_CANVAS)
        {

            svg_rendercanvas(&canvas, js->canvasops, js->canvasopcount, sources[i].node, canvassize(sources[i].node, "width", 300), canvassize(sources[i].node, "height", 150), js->strings, fonts);

        }

        else
        {

            svg_render(&canvas, document, sheet, sources[i].node, styles[sources[i].node].color, styles[sources[i].node].fill);

        }

    }

    if (pixels)
        fs_munmap(heap.target, heap.id);
    else
        heapused = heapbase;

}

static void paintpage(void)
{

    struct image *image = &images[(shown + 1) % IMAGES];
    struct paint_canvas canvas;
    unsigned int limit;
    unsigned int height;
    unsigned char zero = 0;

    scrolled = 0;

    if (!wm || !viewwidth || !viewheight || !image->id)
        return;

    limit = MAXBYTES / 4 / viewwidth;
    height = (viewheight > limit) ? limit : viewheight;

    if (fs_write(image->target, image->id, &zero, 1, viewwidth * height * 4 - 1) != 1)
        return;

    canvas.pixels = fs_mmap(image->target, image->id, 0);
    canvas.width = viewwidth;
    canvas.height = height;
    canvas.top = scrolly;
    canvas.scratch = 0;
    canvas.scratchsize = 0;

    if (heap.id && heapused + PAINT_SCRATCH * 4 <= HEAPSIZE && fs_write(heap.target, heap.id, &zero, 1, heapused + PAINT_SCRATCH * 4 - 1) == 1)
        canvas.scratchsize = PAINT_SCRATCH;

    canvas.heap = (heapused || canvas.scratchsize) ? fs_mmap(heap.target, heap.id, 0) : 0;

    if (canvas.heap && canvas.scratchsize)
        canvas.scratch = canvas.heap + heapused / 4;

    if (canvas.pixels)
        paint_document(&canvas, layout);

    if (canvas.heap)
        fs_munmap(heap.target, heap.id);

    if (!canvas.pixels)
        return;

    if (viewwidth == shownwidth && height == shownheight)
    {

        struct image *front = &images[shown];
        void *pixels = fs_mmap(front->target, front->id, 0);

        if (pixels)
        {

            buffer_copy(pixels, canvas.pixels, viewwidth * height * 4);
            fs_munmap(front->target, front->id);
            channel_sendtext(wm, MESSAGE_TYPE_WMFLUSH, "page");

        }

        fs_munmap(image->target, image->id);

    }

    else
    {

        fs_munmap(image->target, image->id);
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= page source \"mem:%s\" width \"%u\" height \"%u\"\n", image->name, &viewwidth, &height);

        shown = (shown + 1) % IMAGES;
        shownwidth = viewwidth;
        shownheight = height;

    }

}

static unsigned int measurecontainers(void)
{

    unsigned int changed = 0;
    unsigned int node;

    for (node = 1; node < document->nodecount; node++)
    {

        int width = (styles[node].container && layout->boxes[node].placed) ? paint_getcontent(layout, node).w : -1;

        if (sheet->containerwidth[node] != width)
            changed = 1;

        sheet->containerwidth[node] = width;

    }

    return changed;

}

static void render(void)
{

    unsigned int extent;

    if (!wm || !viewwidth || !viewheight)
        return;

    css_compute(sheet, document, styles, viewwidth, viewheight, scheme);

    layout->attempted = (loading.node) ? loading.node : document->nodecount;

    layout_document(layout, viewwidth, viewheight);

    if (sheet->containerrules && measurecontainers())
    {

        css_compute(sheet, document, styles, viewwidth, viewheight, scheme);
        layout_document(layout, viewwidth, viewheight);

    }

    styledcount = document->nodecount;
    styledchange = js->changed;
    laidcount = document->nodecount;
    laidchange = js->changed;
    forcedlayouts = 0;

    extent = (layout->height > (int)viewheight) ? (unsigned int)layout->height : viewheight;

    if (js->scrollrequest)
    {

        scrolly = js->scrollrequest - 1;
        js->scrollrequest = 0;

        if (scrolly > extent - viewheight)
            scrolly = extent - viewheight;

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= frame scroll \"%u\"\n", &scrolly);

    }

    if (scrolly > extent - viewheight)
        scrolly = extent - viewheight;

    js_setscroll(js, scrolly, 0);
    layout_scroll(layout, scrolly);

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= frame extent \"%u\"\n", &extent);
    rasterize();
    paintpage();

}

static void stoploading(void)
{

    loading.node = 0;

    if (loading.pending)
        render();

    loading.pending = 0;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= stop mode \"disabled\"\n");

}

static void loadnextpicture(void)
{

    while (loading.node && loading.node < document->nodecount)
    {

        unsigned int node = loading.node++;
        unsigned int element = document->nodes[node].type == HTML_NODE_ELEMENT;
        char *src = (document->nodes[node].tag == HTML_TAG_IMG) ? html_getattribute(document, node, "src") : 0;
        char url[URLSIZE];

        if (!src && !(element && (css_backgroundurl(sheet, &styles[node]) || css_maskurl(sheet, &styles[node]))))
            continue;

        heapused = heapbase;

        if (src && buffer_match(src, "data:", 5))
            layout->picture[node] = loadpicture(src);
        else if (src && resolve(url, URLSIZE, base, src) && issafe(url))
            layout->picture[node] = loadpicture(url);

        if (element)
        {

            layout->background[node] = loadbackground(node);
            layout->mask[node] = loadmask(node);

        }

        heapbase = heapused;

        if ((src && layout->picture[node]) || layout->background[node] || layout->mask[node])
            loading.pending = 1;

        break;

    }

    if (loading.node >= document->nodecount)
        stoploading();
    else if (loading.pending && picturecount > loading.shown)
    {

        render();

        loading.shown = picturecount;
        loading.pending = 0;

    }

}

static void showstate(void)
{

    unsigned int titlenode = html_gettitle(document);
    char title[TITLESIZE];

    if (titlenode)
        sanitize(title, TITLESIZE, html_getstring(document, document->nodes[titlenode].text), document->nodes[titlenode].length);
    else
        title[0] = '\0';

    if (title[0])
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"%s - Browser\"\n", title);
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Browser\"\n");

    copystring(typed, URLSIZE, current, cstring_length(current));
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= address label \"%s\"\n= back mode \"%s\"\n= forward mode \"%s\"\n", current, (historyindex > 0) ? "normal" : "disabled", (historyindex + 1 < historycount) ? "normal" : "disabled");

}

static void applyscheme(void)
{

    js->dark = scheme == CSS_SCHEME_DARK;

    if (settings.javascript)
        js_dispatch(js, JS_MEDIA, "change");

    render();

}

static void pushhistory(char *url)
{

    if (historycount)
        historycount = historyindex + 1;

    if (historycount == HISTORY)
    {

        unsigned int i;

        for (i = 1; i < HISTORY; i++)
            buffer_copy(history[i - 1], history[i], URLSIZE);

        historycount--;

    }

    copystring(history[historycount], URLSIZE, url, cstring_length(url));

    historyindex = historycount;
    historycount++;

}

static unsigned int isscript(unsigned int node)
{

    char *type = html_getattribute(document, node, "type");

    if (document->nodes[node].tag != HTML_TAG_SCRIPT)
        return 0;

    return !type || !type[0] || matchsuffix(type, "javascript") || matchsuffix(type, "ecmascript");

}

static unsigned int istype(unsigned int node, char *wanted)
{

    char *type = html_getattribute(document, node, "type");

    return document->nodes[node].tag == HTML_TAG_SCRIPT && type && cstring_match(type, wanted);

}

static unsigned int isconnected(unsigned int node)
{

    while (node && node != document->html)
        node = document->nodes[node].parent;

    return node && node == document->html;

}

static unsigned int addstyles(void)
{

    unsigned int added = 0;
    unsigned int node;

    for (node = 1; node < document->nodecount; node++)
    {

        unsigned int tag = document->nodes[node].tag;

        if ((tag == HTML_TAG_STYLE || (tag == HTML_TAG_LINK && !isstyled(node))) && isconnected(node))
            added += loadstyle(node);

    }

    return added;

}

static void restyle(void)
{

    if (styledcount != document->nodecount || styledchange != js->changed)
    {

        addstyles();
        css_compute(sheet, document, styles, viewwidth, viewheight, scheme);

        styledcount = document->nodecount;
        styledchange = js->changed;

    }

}

static void forcelayout(void)
{

    if (!viewwidth || !viewheight || forcedlayouts >= FORCEDLAYOUTS || (laidcount == document->nodecount && laidchange == js->changed))
        return;

    forcedlayouts++;

    restyle();

    layout->attempted = (loading.node) ? loading.node : document->nodecount;

    layout_document(layout, viewwidth, viewheight);

    laidcount = document->nodecount;
    laidchange = js->changed;

}

static void measurenode(unsigned int node, struct js_rect *rect)
{

    forcelayout();

    rect->x = (node < HTML_NODES && layout->boxes[node].placed) ? layout->boxes[node].x : 0;
    rect->y = (node < HTML_NODES && layout->boxes[node].placed) ? layout->boxes[node].y : 0;
    rect->w = (node < HTML_NODES && layout->boxes[node].placed) ? layout->boxes[node].w : 0;
    rect->h = (node < HTML_NODES && layout->boxes[node].placed) ? layout->boxes[node].h : 0;

}

static int pixels(struct css_length *length)
{

    return (length->unit == CSS_UNIT_PX) ? length->value : 0;

}

static unsigned int computedstyle(unsigned int node, char *property, char *out, unsigned int size)
{

    struct layout_box *box;
    struct css_style *style;
    int length;

    if (cstring_match(property, "width") || cstring_match(property, "height"))
        forcelayout();

    restyle();

    if (node >= document->nodecount || document->nodes[node].type != HTML_NODE_ELEMENT)
        return 0;

    box = &layout->boxes[node];
    style = &styles[node];

    if (box->placed && cstring_match(property, "width"))
    {

        length = box->w - style->borderwidth[CSS_LEFT] - style->borderwidth[CSS_RIGHT] - pixels(&style->padding[CSS_LEFT]) - pixels(&style->padding[CSS_RIGHT]);

        return cstring_write_fmt(out, size, 0, "%ipx", &length);

    }

    if (box->placed && cstring_match(property, "height"))
    {

        length = box->h - style->borderwidth[CSS_TOP] - style->borderwidth[CSS_BOTTOM] - pixels(&style->padding[CSS_TOP]) - pixels(&style->padding[CSS_BOTTOM]);

        return cstring_write_fmt(out, size, 0, "%ipx", &length);

    }

    return css_serialize(style, property, out, size);

}

static unsigned int issaferequest(struct js_request *request)
{

    return buffer_findbyte(request->type, cstring_length(request->type), '"') == cstring_length(request->type) && cstring_length(request->type) < TYPESIZE && request->count < MESSAGE_SIZE;

}

static void fetchurl(struct js_request *request, struct js_response *response)
{

    struct request how;
    struct page fetched;
    char url[URLSIZE];
    char saved[ERRORSIZE];

    response->data = source;
    response->count = 0;
    response->status = 0;

    if (!resolve(url, URLSIZE, base, request->url) || !issafe(url) || !issaferequest(request))
        return;

    how.method = request->method;
    how.body = request->body;
    how.count = request->count;
    how.type = request->type;

    buffer_copy(saved, error, ERRORSIZE);

    response->count = fetchpage(url, &how, &fetched);
    response->status = (error[0]) ? 0 : httpstatus;

    buffer_copy(error, saved, ERRORSIZE);

}

static unsigned int runmodule(unsigned int node)
{

    char *src = html_getattribute(document, node, "src");
    unsigned int errors = js->errors;

    js->script = 0;

    if (src)
    {

        char url[URLSIZE];

        if (!resolve(url, URLSIZE, base, src) || !issafe(url))
            return 0;

        js_runmodule(js, url, 0, 0);

    }

    else if (document->nodes[node].first)
    {

        struct html_node *text = &document->nodes[document->nodes[node].first];

        js_runmodule(js, current, html_getstring(document, text->text), text->length);

    }

    return js->errors == errors;

}

static unsigned int runscript(unsigned int node)
{

    char *src = html_getattribute(document, node, "src");

    if (istype(node, "module"))
        return runmodule(node);

    js->script = node;

    if (src)
    {

        char url[URLSIZE];
        struct page script;

        if (!resolve(url, URLSIZE, base, src) || !issafe(url))
            return 0;

        if (!load(url, &script))
            return 0;

        js_run(js, source, script.count);

    }

    else if (document->nodes[node].first)
    {

        struct html_node *text = &document->nodes[document->nodes[node].first];

        js_run(js, html_getstring(document, text->text), text->length);

    }

    return 1;

}

static void runwritten(void)
{

    unsigned int next = 0;

    while (next < js->writtencount)
    {

        unsigned int node = js->written[next++];

        if ((isscript(node) || istype(node, "module")) && isconnected(node))
            runscript(node);

    }

    js->writtencount = 0;

}

static unsigned int runadded(void)
{

    unsigned int ran = 0;
    unsigned int i;

    for (i = 0; i < js->scriptcount; i++)
    {

        unsigned int node = js->scripts[i];

        if (!node || !isconnected(node) || !(isscript(node) || istype(node, "module")))
            continue;

        js->scripts[i] = 0;

        js_dispatch(js, node, (runscript(node)) ? "load" : "error");

        js->script = 0;
        ran++;

    }

    return ran;

}

static void settle(void)
{

    unsigned int round;

    for (round = 0; round < SETTLEROUNDS; round++)
    {

        unsigned int pending = js->timercount;

        js_runtimers(js);

        if (!runadded() && !pending)
            break;

    }

}

static void runscripts(void)
{

    unsigned int count = document->nodecount;
    unsigned int node;

    js_reset(js, document, scheme == CSS_SCHEME_DARK, system_unixtime("clock/0"));
    js_setview(js, viewwidth, viewheight, measurenode, computedstyle);
    js_setloader(js, fetchurl);
    js_setlocation(js, current);
    writecookies(cookieline, COOKIESIZE, current);
    js_setcookie(js, cookieline);
    js_setnavigator(js, settings.useragent, settings.cookies);

    if (!settings.javascript)
        return;

    for (node = 1; node < count; node++)
    {

        if (istype(node, "importmap") && document->nodes[node].first)
        {

            struct html_node *text = &document->nodes[document->nodes[node].first];

            js_setimportmap(js, html_getstring(document, text->text), text->length);

        }

        else if (isscript(node))
        {

            runscript(node);
            runwritten();

        }

    }

    for (node = 1; node < count; node++)
    {

        if (istype(node, "module") && isconnected(node))
            runmodule(node);

    }

    js->script = 0;

    runadded();
    js_dispatch(js, 0, "DOMContentLoaded");
    runadded();
    js_dispatch(js, 0, "load");
    settle();
    addstyles();

}

static unsigned int istag(unsigned int node, char *name)
{

    return node && document->nodes[node].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(document, document->nodes[node].name), name);

}

static unsigned int isinput(unsigned int node, char *type)
{

    char *value = (istag(node, "input")) ? html_getattribute(document, node, "type") : 0;

    return value && cstring_match(value, type);

}

static unsigned int formof(unsigned int node)
{

    while (node && !istag(node, "form"))
        node = document->nodes[node].parent;

    return node;

}

static unsigned int findcontrol(unsigned int node)
{

    unsigned int root;
    char *target;

    while (node && !istag(node, "label"))
    {

        if (istag(node, "input"))
            return node;

        node = document->nodes[node].parent;

    }

    if (!node)
        return 0;

    target = html_getattribute(document, node, "for");
    root = (target) ? 0 : node;

    for (node = html_next(document, root, root); node; node = html_next(document, node, root))
    {

        char *id = (istag(node, "input")) ? html_getattribute(document, node, "id") : 0;

        if (istag(node, "input") && (!target || (id && cstring_match(id, target))))
            return node;

    }

    return 0;

}

static unsigned int activate(unsigned int node)
{

    unsigned int control = findcontrol(node);
    char *name = (control) ? html_getattribute(document, control, "name") : 0;

    if (!control || html_getattribute(document, control, "disabled"))
        return 0;

    if (isinput(control, "checkbox"))
    {

        if (html_getattribute(document, control, "checked"))
            html_removeattribute(document, control, "checked");
        else
            html_setattribute(document, control, "checked", "checked");

    }

    else if (isinput(control, "radio") && !html_getattribute(document, control, "checked"))
    {

        for (node = html_next(document, 0, 0); node && name; node = html_next(document, node, 0))
        {

            char *other = (isinput(node, "radio")) ? html_getattribute(document, node, "name") : 0;

            if (other && cstring_match(other, name) && formof(node) == formof(control))
                html_removeattribute(document, node, "checked");

        }

        html_setattribute(document, control, "checked", "checked");

    }

    else
    {

        return 0;

    }

    return control;

}

static unsigned int clicknode(unsigned int node)
{

    unsigned int control = activate(node);
    unsigned int handled = settings.javascript && js_click(js, node);

    if (control && settings.javascript)
    {

        js_dispatch(js, control, "input");
        js_dispatch(js, control, "change");

        handled = 1;

    }

    if (handled)
    {

        settle();
        addstyles();

    }

    while (node)
    {

        unsigned int parent = document->nodes[node].parent;

        if (istag(node, "summary") && istag(parent, "details"))
        {

            if (html_getattribute(document, parent, "open"))
                html_removeattribute(document, parent, "open");
            else
                html_setattribute(document, parent, "open", "open");

            handled = 1;

        }

        node = parent;

    }

    return handled || control;

}

static void takescripted(void)
{

    char *cookie = js_getcookie(js);
    struct js_request navigation;

    js_navigation(js, &navigation);

    if (cookie)
    {

        char host[COOKIEHOST];
        unsigned int length = cstring_length(cookie);
        unsigned int start = 0;

        hostof(host, COOKIEHOST, current);

        while (start < length)
        {

            unsigned int stop = start + buffer_findbyte(cookie + start, length - start, '\n');

            storecookie(host, cookie + start, stop - start);

            start = stop + 1;

        }

    }

    if (navigation.url && !(resolve(scripted, URLSIZE, base, navigation.url) && issafe(scripted)))
        scripted[0] = '\0';

    posting = navigation.url && scripted[0] && !cstring_match(navigation.method, "GET") && issaferequest(&navigation);

    if (posting)
    {

        buffer_copy(postbody, navigation.body, navigation.count);
        copystring(posttype, TYPESIZE, navigation.type, cstring_length(navigation.type));

        post.body = postbody;
        post.count = navigation.count;
        post.type = posttype;

    }

}

static void metarefresh(void)
{

    unsigned int node;

    for (node = 1; node < document->nodecount; node++)
    {

        char *equiv = (document->nodes[node].type == HTML_NODE_ELEMENT) ? html_getattribute(document, node, "http-equiv") : 0;
        char *content = (equiv) ? html_getattribute(document, node, "content") : 0;
        unsigned int length = (content) ? cstring_length(content) : 0;
        unsigned int delay = 0;
        unsigned int i;

        if (!content || !matchprefix(equiv, cstring_length(equiv), "refresh"))
            continue;

        for (i = 0; cstring_isdigit(content[i]); i++)
            delay = delay * 10 + content[i] - '0';

        for (; i < length && !matchprefix(content + i, length - i, "url="); i++);

        if (i < length)
        {

            char link[URLSIZE];
            unsigned int start = i + 4 + (content[i + 4] == '\'' || content[i + 4] == '"');
            unsigned int stop = length;

            if (stop > start && (content[stop - 1] == '\'' || content[stop - 1] == '"'))
                stop--;

            copystring(link, URLSIZE, content + start, stop - start);

            if (!(resolve(scripted, URLSIZE, base, link) && issafe(scripted)))
                scripted[0] = '\0';

        }

        else
        {

            copystring(scripted, URLSIZE, current, cstring_length(current));

        }

        if (delay > REFRESHDELAY && cstring_match(scripted, current))
            scripted[0] = '\0';

        return;

    }

}

static char *gethome(void)
{

    char *home = config_getstring("homepage");
    unsigned int length = cstring_length(home);

    return (length && length < URLSIZE) ? home : "about:home";

}

static void navigate(char *url, unsigned int push, struct request *request)
{

    char target[URLSIZE];
    struct page loaded;
    unsigned int start = 0;

    scripted[0] = '\0';
    posting = 0;

    while (url[start] == ' ')
        start++;

    copystring(target, URLSIZE, url + start, cstring_length(url + start));

    if (!target[0])
        copystring(target, URLSIZE, gethome(), cstring_length(gethome()));

    if (!findscheme(target) && !findservice(target))
    {

        char full[URLSIZE];

        cstring_write_fmt(full, URLSIZE, 0, "http://%s\\0", target);
        copystring(target, URLSIZE, full, cstring_length(full));

    }

    if (push)
        pushhistory(target);

    copystring(current, URLSIZE, target, cstring_length(target));
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Loading - Browser\"\n= stop mode \"normal\"\n");

    copystring(fetched, URLSIZE, target, cstring_length(target));

    if (issafe(target))
    {

        fetchpage(target, request, &loaded);

    }

    else
    {

        seterror("The address contains characters that are not supported.");

        setpage(&loaded, 0, 0);

    }

    copystring(current, URLSIZE, fetched, cstring_length(fetched));
    copystring(history[historyindex], URLSIZE, current, cstring_length(current));

    if (loaded.count && loaded.kind == PAGE_OTHER)
    {

        if (loaded.count > 8 && (buffer_match(source, "\x89PNG", 4) || buffer_match(source, "\xFF\xD8\xFF", 3)))
        {

            loaded.count = cstring_write_fmt(source, SOURCESIZE, 0, "<html><body style=\"margin:0\"><img src=\"%s\"></body></html>", current);
            loaded.kind = PAGE_HTML;

        }

        else if (!findscheme(current) && system_run(0, "plumb -data \"%s\"", current))
        {

            loaded.count = cstring_write_fmt(source, SOURCESIZE, 0, "<html><body><p>Opened <code>%s</code> in another program.</p></body></html>", current);
            loaded.kind = PAGE_HTML;

        }

        else
        {

            seterror("This kind of content can not be shown.");

            loaded.count = 0;

        }

    }

    if (!loaded.count)
        showerror(target);
    else if (loaded.kind == PAGE_TEXT)
        html_parsetext(document, source, loaded.count);
    else
        html_parse(document, source, loaded.count);

    buffer_clear(layout->boxes, sizeof (struct layout_box) * HTML_NODES);
    loadstyles();
    runscripts();
    takescripted();

    if (!scripted[0])
        metarefresh();

    addpictures();
    showstate();

    scrolly = 0;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= frame scroll \"0\"\n");
    render();

}

static void loadfonts(void)
{

    unsigned int i;

    for (i = 0; i < FONT_FACES; i++)
        font_load(fonts, i, fs_read_path(fontpaths[i], fonts->faces[i].data, FONT_DATA));

}

static unsigned int mapstore(struct image *image, struct image *jsimage)
{

    struct store *store = (image->id) ? fs_mmap(image->target, image->id, sizeof (struct store)) : 0;

    js = (store && jsimage->id) ? fs_mmap(jsimage->target, jsimage->id, sizeof (struct js_engine)) : 0;

    if (!js)
    {

        if (store)
            fs_munmap(image->target, image->id);

        return 0;

    }

    document = &store->document;
    sheet = &store->sheet;
    styles = store->styles;
    layout = &store->layout;
    svgdocument = &store->svgdocument;
    jpeg = &store->jpeg;
    fonts = &store->fonts;
    source = store->source;

    return 1;

}

static unsigned int readswitch(char *value, unsigned int fallback)
{

    if (cstring_match(value, "on"))
        return 1;

    if (cstring_match(value, "off"))
        return 0;

    return fallback;

}

static void readconfig(void)
{

    char *value = config_getstring("scheme");
    char *agent = config_getstring("useragent");
    unsigned int length = cstring_length(agent);

    settings.javascript = readswitch(config_getstring("javascript"), settings.javascript);
    settings.cookies = readswitch(config_getstring("cookies"), settings.cookies);

    if (length && length < AGENTSIZE && buffer_findbyte(agent, length, '"') == length)
        copystring(settings.useragent, AGENTSIZE, agent, length);

    if (cstring_match(value, "dark"))
        scheme = CSS_SCHEME_DARK;
    else if (cstring_match(value, "light"))
        scheme = CSS_SCHEME_LIGHT;

}

static void focusaddress(unsigned int markall)
{

    channel_sendtext(wm, MESSAGE_TYPE_WMFOCUS, "addressbox");

    if (markall)
    {

        struct {struct message_wmselect wmselect; char id[MESSAGE_IDSIZE];} message;

        buffer_clear(&message, sizeof (message));
        buffer_copy(message.id, "addressbox", 10);

        message.wmselect.anchor = 0;
        message.wmselect.end = cstring_length(typed);

        channel_send(wm, MESSAGE_TYPE_WMSELECT, sizeof (message), &message);

    }

}

static void onmain(struct message *message)
{

    wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "root:data/browser/alfi/browser.alfi";
        char *url = (starturl[0]) ? starturl : config_getstring("url");

        createimage(&engine, createimage(&tables, createimage(&heap, createimage(&images[1], createimage(&images[0], 0)))));

        if (mapstore(&tables, &engine))
        {

            layout->document = document;
            layout->styles = styles;
            layout->gradients = sheet->gradients;
            layout->grids = sheet->grids;
            layout->fonts = fonts;
            layout->pictures = pictures;

            loadfonts();
            channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
            focusaddress(0);

            config = channel_lookup(config_getstring("config-service"));

            readconfig();

            navigate((url[0]) ? url : gethome(), 1, &get);

            if (config)
                channel_send(config, MESSAGE_TYPE_LINK, cstring_length("browser"), "browser");

            while (channel_wait((loading.node || scripted[0]) ? 0 : MESSAGE_FLAG_BLOCK))
            {

                if (scrolled)
                    paintpage();

                if (scripted[0])
                {

                    char next[URLSIZE];

                    copystring(next, URLSIZE, scripted, cstring_length(scripted));
                    navigate(next, 0, (posting) ? &post : &get);

                }

                else if (loading.node)
                {

                    loadnextpicture();

                }

            }

            if (config)
                channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

            channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);
            fs_munmap(engine.target, engine.id);
            fs_munmap(tables.target, tables.id);

        }

        removeimage(&images[0]);
        removeimage(&images[1]);
        removeimage(&heap);
        removeimage(&tables);
        removeimage(&engine);

    }

}

static void onconfig(struct message *message)
{

    unsigned int old = scheme;

    readconfig();

    if (wm && scheme != old)
        applyscheme();

}

static void onchange(struct message *message)
{

    if (message->source == config)
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

}

static void ondata(struct message *message)
{

    char url[MESSAGE_PATHSIZE];
    unsigned int length = buffer_write(url, MESSAGE_PATHSIZE - 1, message->data, message->length, 0);

    while (length && (url[length - 1] == '\n' || url[length - 1] == '\r' || url[length - 1] == ' '))
        length--;

    if (!length)
        return;

    url[length] = '\0';

    if (wm)
        navigate(url, 1, &get);
    else
        buffer_write(starturl, MESSAGE_PATHSIZE, url, length + 1, 0);

}

static unsigned int readnumber(char *line, unsigned int length, char *key)
{

    struct line_value value = line_getvalue(line, length, key);

    return cstring_read_value(value.start, value.length, 10);

}

static void onwmkeypress(struct message *message)
{

    struct message_wmkeypress *wmkeypress = message_validate(MESSAGE_TYPE_WMKEYPRESS, message->data, message->length);

    if (wmkeypress && wmkeypress->id == KEYS_KEY_L && (wmkeypress->keymod & KEYS_MOD_CTRL))
        focusaddress(1);

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int count = event->length - 1;
        unsigned int length = buffer_findbyte(data, count, '\n');
        char *text = data + length + (length < count);

        if (line_iskind(data, length, "address"))
        {

            copystring(typed, URLSIZE, text, cstring_length(text));

        }

        else if (line_iskind(data, length, "go"))
        {

            navigate(typed, 1, &get);

        }

        else if (line_iskind(data, length, "back"))
        {

            if (historyindex > 0)
                navigate(history[--historyindex], 0, &get);

        }

        else if (line_iskind(data, length, "forward"))
        {

            if (historyindex + 1 < historycount)
                navigate(history[++historyindex], 0, &get);

        }

        else if (line_iskind(data, length, "reload"))
        {

            navigate(current, 0, &get);

        }

        else if (line_iskind(data, length, "stop"))
        {

            scripted[0] = '\0';

            stoploading();

        }

        else if (line_iskind(data, length, "resize"))
        {

            unsigned int width = readnumber(data, length, "width");
            unsigned int height = readnumber(data, length, "height");

            if (width != viewwidth || height != viewheight)
            {

                viewwidth = width;
                viewheight = height;

                render();

            }

        }

        else if (line_iskind(data, length, "scroll"))
        {

            unsigned int y = readnumber(data, length, "y");

            if (y != scrolly)
            {

                scrolly = y;
                js->changed = 0;

                if (settings.javascript)
                    js_setscroll(js, scrolly, 1);

                if (js->changed || js->scrollrequest)
                {

                    takescripted();
                    addstyles();
                    render();

                }

                else
                {

                    layout_scroll(layout, scrolly);

                    if (fetching)
                        paintpage();
                    else
                        scrolled = 1;

                }

            }

        }

        else if (line_iskind(data, length, "click"))
        {

            unsigned int x = readnumber(data, length, "x");
            unsigned int y = readnumber(data, length, "y");
            unsigned int anchor = layout_findlink(layout, x, y);
            char url[URLSIZE];

            if (clicknode(layout_findnode(layout, x, y)))
            {

                takescripted();
                render();

            }

            else if (anchor && resolve(url, URLSIZE, base, html_getattribute(document, anchor, "href")))
                navigate(url, 1, &get);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);
    channel_bind(MESSAGE_TYPE_WMKEYPRESS, onwmkeypress);

}

