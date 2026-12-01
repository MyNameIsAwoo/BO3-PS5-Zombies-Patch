#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PROFILE_DIR "/data/homebrew/bo3-zombies-patch"
#define PROFILE_PATH PROFILE_DIR "/profile.ini"

static const char profile[] =
    "schema_version=1\n"
    "title_id=CUSA02290\n"
    "app_version=01.33\n"
    "display_width=1920\n"
    "display_height=1080\n"
    "display_target_hz=120\n"
    "zombies_target_fps=120\n"
    "zombies_fov=stock\n"
    "zombies_aa=stock\n"
    "zombies_fast_restart=off\n";

struct NotificationRequest {
    char reserved[45];
    char message[3075];
};

int sceKernelSendNotificationRequest(int device, struct NotificationRequest *request,
                                     size_t size, int blocking);

static void report(const char *message)
{
    struct NotificationRequest request = {0};
    snprintf(request.message, sizeof request.message, "%s", message);
    puts(message);
    sceKernelSendNotificationRequest(0, &request, sizeof request, 0);
}

int main(void)
{
    if ((mkdir("/data/homebrew", 0755) != 0 && errno != EEXIST) ||
        (mkdir(PROFILE_DIR, 0755) != 0 && errno != EEXIST)) {
        report("BO3 setup: could not create the profile directory.");
        return 1;
    }

    char temporary_path[] = PROFILE_DIR "/profile.XXXXXX";
    int fd = mkstemp(temporary_path);
    if (fd < 0) {
        report("BO3 setup: could not open a temporary profile.");
        return 1;
    }

    FILE *stream = fdopen(fd, "w");
    if (stream == NULL) {
        close(fd);
        unlink(temporary_path);
        report("BO3 setup: could not write the profile.");
        return 1;
    }

    int written = fputs(profile, stream);
    int closed = fclose(stream);
    if (written == EOF || closed == EOF) {
        unlink(temporary_path);
        report("BO3 setup: could not save the profile.");
        return 1;
    }

    int published = link(temporary_path, PROFILE_PATH);
    int publish_error = published < 0 ? errno : 0;
    unlink(temporary_path);

    if (published == 0) {
        report("BO3 setup: profile created. Gameplay and display hooks are pending.");
        return 0;
    }
    if (publish_error == EEXIST) {
        report("BO3 setup: profile already exists. Gameplay and display hooks are pending.");
        return 0;
    }
    report("BO3 setup: could not publish the profile.");
    return 1;
}
