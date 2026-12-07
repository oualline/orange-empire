/**
 * @brief Create the shared memory status block
 */
#include <cerrno>
#include <cstring>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

#include "status.h"

/**
 * @brief Create (or re-create) the shared status memory, zeroed
 *
 * Any old object is removed first, since the last program to use it
 * may have had a different layout.
 *
 * @return Pointer to the shared memory or nullptr on error
 */
struct SharedStatus* StatusCreate(void)
{
    shm_unlink(STATUS_NAME);	// Ignore errors, it may not exist

    int fd = shm_open(STATUS_NAME, O_CREAT | O_RDWR, 0644);
    if (fd < 0) {
	syslog(LOG_WARNING, "Unable to create shared memory %s: %s -- no status available",
		STATUS_NAME, strerror(errno));
	return (nullptr);
    }
    fchmod(fd, 0644);	// Get around the umask so status can read it

    if (ftruncate(fd, sizeof(struct SharedStatus)) != 0) {
	syslog(LOG_WARNING, "Unable to size shared memory %s: %s -- no status available",
		STATUS_NAME, strerror(errno));
	close(fd);
	return (nullptr);
    }
    void* mem = mmap(nullptr, sizeof(struct SharedStatus),
	    PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);		// The mapping stays after the close
    if (mem == MAP_FAILED) {
	syslog(LOG_WARNING, "Unable to map shared memory %s: %s -- no status available",
		STATUS_NAME, strerror(errno));
	return (nullptr);
    }
    memset(mem, 0, sizeof(struct SharedStatus));
    static_cast<struct SharedStatus*>(mem)->Magic = STATUS_MAGIC;
    return (static_cast<struct SharedStatus*>(mem));
}
