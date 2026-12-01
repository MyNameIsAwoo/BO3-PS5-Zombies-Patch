#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <event2/buffer.h>
#include <event2/event.h>
#include <event2/http.h>
#include "menu_html.h"

#define LOCAL "127.0.0.1"
#define MENU_HOST LOCAL ":23901"
#define MENU_URL "http://" MENU_HOST "/"
#define PATCH_PAGE "/xml_orbis/CUSA02290.xml"
#define MAX_PAGE (1024 * 1024)

extern uint32_t sceLncUtilGetAppIdOfRunningBigApp(void);
extern int sceLncUtilGetAppTitleId(uint32_t, char *);
extern int sceSystemServiceLaunchWebBrowser(const char *, void *);
extern int sceUserServiceInitialize(const void *);
extern int sceUserServiceGetForegroundUser(int *);
extern int scePadInit(void);
extern int scePadOpen(int, int, int, const void *);
extern int scePadReadState(int, void *);
extern int scePadClose(int);

struct upstream {
    struct event_base *base;
    struct evbuffer *body;
    int status;
};

static void received(struct evhttp_request *req, void *arg)
{
    struct upstream *r = arg;
    if (req && evbuffer_add_buffer(r->body, evhttp_request_get_input_buffer(req)) == 0)
        r->status = evhttp_request_get_response_code(req);
    event_base_loopbreak(r->base);
}

/* A bounded, independent event loop for a single local Patch Manager request. */
static int fetch_page(unsigned short port, const char *path, struct evbuffer *body)
{
    struct upstream r = {event_base_new(), body, 0};
    if (!r.base) return 0;
    struct evhttp_connection *conn = evhttp_connection_base_new(r.base, NULL, LOCAL, port);
    if (conn) {
        evhttp_connection_set_timeout(conn, 3);
        evhttp_connection_set_max_body_size(conn, MAX_PAGE);
        struct evhttp_request *req = evhttp_request_new(received, &r);
        if (req) {
            evhttp_add_header(evhttp_request_get_output_headers(req), "Host",
                              port == 23901 ? MENU_HOST : LOCAL ":23900");
            if (evhttp_make_request(conn, req, EVHTTP_REQ_GET, path) == 0)
                event_base_dispatch(r.base);
        }
        evhttp_connection_free(conn);
    }
    event_base_free(r.base);
    return r.status;
}

static int set_patch(const char *path, struct evbuffer *page)
{
    /* /set/<8 hex digits>/<0 or 1> */
    if (strlen(path) != 15 || path[13] != '/' || (path[14] != '0' && path[14] != '1'))
        return 400;
    for (int i = 5; i < 13; ++i)
        if (!isxdigit((unsigned char)path[i])) return 400;

    if (fetch_page(23900, PATCH_PAGE, page) != 200) return 502;
    char link[64];
    snprintf(link, sizeof(link), "href='/toggle?hash=%.8s&amp;v=", path + 5);
    struct evbuffer_ptr match = evbuffer_search(page, link, strlen(link), NULL);
    if (match.pos < 0) return 404;
    evbuffer_drain(page, evbuffer_get_length(page));
    char url[48];
    snprintf(url, sizeof(url), "/toggle?hash=%.8s&v=%c", path + 5, path[14]);
    return fetch_page(23900, url, page) == 204 ? 204 : 502;
}

static void handle_request(struct evhttp_request *req, void *unused)
{
    (void)unused;
    const char *host = evhttp_find_header(evhttp_request_get_input_headers(req), "Host");
    if (!host || strcmp(host, MENU_HOST)) {
        evhttp_send_error(req, 403, NULL);
        return;
    }
    const char *path = evhttp_request_get_uri(req);
    int method = evhttp_request_get_command(req);
    int status = 404;
    const char *type = "text/plain; charset=utf-8";
    struct evbuffer *body = evbuffer_new();
    if (!body) { evhttp_send_error(req, 503, NULL); return; }
    if (method == EVHTTP_REQ_GET && !strcmp(path, "/")) {
        type = "text/html; charset=utf-8";
        status = evbuffer_add(body, bo3_menu_html, bo3_menu_html_len) == 0 ? 200 : 503;
    } else if (method == EVHTTP_REQ_GET && !strcmp(path, "/state")) {
        status = fetch_page(23900, PATCH_PAGE, body) == 200 ? 200 : 502;
    } else if (method == EVHTTP_REQ_GET && !strcmp(path, "/health")) {
        evbuffer_add_printf(body, "BO3 Zombies Menu");
        status = 200;
    } else if (method == EVHTTP_REQ_POST && !strncmp(path, "/set/", 5)) {
        const char *key = evhttp_find_header(evhttp_request_get_input_headers(req), "X-BO3-Menu");
        status = key && !strcmp(key, "1") ? set_patch(path, body) : 403;
    }
    struct evkeyvalq *headers = evhttp_request_get_output_headers(req);
    evhttp_add_header(headers, "Cache-Control", "no-store");
    evhttp_add_header(headers, "Content-Type", type);
    evhttp_add_header(headers, "Content-Security-Policy",
        "default-src 'none'; connect-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; frame-ancestors 'none'");
    if (status >= 400) evhttp_send_error(req, status, NULL);
    else evhttp_send_reply(req, status, NULL, body);
    evbuffer_free(body);
}

static int running_bo3(void)
{
    char title[32] = {0};
    uint32_t id = sceLncUtilGetAppIdOfRunningBigApp();
    return (int32_t)id > 0 && sceLncUtilGetAppTitleId(id, title) == 0 && !strcmp(title, "CUSA02290");
}

static void open_menu(void)
{
    int rc = sceSystemServiceLaunchWebBrowser(MENU_URL, NULL);
    if (rc) fprintf(stderr, "BO3 menu browser launch failed (%#x)\n", (unsigned)rc);
}

struct controller {
    int handle, user, scans;
    uint32_t previous;
    int has_sample;
};

static void poll_pad(evutil_socket_t fd, short flags, void *arg)
{
    (void)fd;
    (void)flags;
    struct controller *pad = arg;
    if (pad->scans-- <= 0) {
        pad->scans = 49;
        int user = -1;
        if (!running_bo3() || sceUserServiceGetForegroundUser(&user) < 0)
            user = -1;
        if (pad->handle >= 0 && pad->user != user) {
            scePadClose(pad->handle);
            pad->handle = -1;
            pad->has_sample = 0;
        }
        pad->user = user;
        if (user >= 0 && pad->handle < 0) pad->handle = scePadOpen(user, 0, 0, NULL);
    }
    if (pad->handle < 0) return;
    _Alignas(16) unsigned char sample[256] = {0};
    if (scePadReadState(pad->handle, sample) < 0 || !sample[0x4c]) {
        scePadClose(pad->handle);
        pad->handle = -1;
        pad->has_sample = 0;
        return;
    }
    uint32_t buttons;
    memcpy(&buttons, sample, sizeof(buttons));
    const uint32_t touch = 0x100000, chord = touch | 0x400 | 0x800;
    if (pad->has_sample && !(pad->previous & touch) && (buttons & chord) == chord && running_bo3())
        open_menu();
    pad->has_sample = 1;
    pad->previous = buttons;
}

int main(void)
{
    signal(SIGPIPE, SIG_IGN);
    struct event_base *base = event_base_new();
    if (!base) return 1;
    struct evhttp *http = evhttp_new(base);
    if (!http) { event_base_free(base); return 1; }
    evhttp_set_max_headers_size(http, 8192);
    evhttp_set_max_body_size(http, 1024);
    evhttp_set_timeout(http, 3);
    evhttp_set_gencb(http, handle_request, NULL);
    if (evhttp_bind_socket(http, LOCAL, 23901) < 0) {
        struct evbuffer *health = evbuffer_new();
        int found = health && fetch_page(23901, "/health", health) == 200
            && evbuffer_get_length(health) == strlen("BO3 Zombies Menu")
            && evbuffer_search(health, "BO3 Zombies Menu", strlen("BO3 Zombies Menu"), NULL).pos == 0;
        if (found) open_menu();
        if (health) evbuffer_free(health);
        evhttp_free(http);
        event_base_free(base);
        return found ? 0 : 1;
    }
    sceUserServiceInitialize(NULL);
    scePadInit();
    struct controller pad = {.handle = -1, .user = -1};
    struct timeval interval = {0, 20000};
    struct event *timer = event_new(base, -1, EV_PERSIST, poll_pad, &pad);
    int rc = 1;
    if (timer && event_add(timer, &interval) == 0) {
        if (running_bo3()) open_menu();
        rc = event_base_dispatch(base) < 0;
    }
    if (timer) event_free(timer);
    if (pad.handle >= 0) scePadClose(pad.handle);
    evhttp_free(http);
    event_base_free(base);
    return rc;
}
