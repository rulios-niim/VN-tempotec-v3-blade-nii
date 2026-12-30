#ifndef READAHEAD_H
#define READAHEAD_H

#include <stdbool.h>

// ---------------------------------------------------------------------------
// The next track, read off the card before it is needed.
//
// While a track plays, the parts of the next one that opening it reads are
// read here first, into the kernel's page cache: the start of the file up to
// and a little past where its audio begins, its end (where many formats keep
// tags or an index), and an MP4's moov atom wherever it is.
//
// One file at a time, the newest asked for wins, on a thread below the
// interface.
// ---------------------------------------------------------------------------

void readahead_set_picture_known(bool (*known)(const char *path));
void readahead_file(const char *path);

#endif // READAHEAD_H
