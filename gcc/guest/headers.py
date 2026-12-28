"""Embed the SDK headers as a fallback for libcpp on a minimal guest."""
import json
def headers(sdk,out,put):
    lines=['static const char *guest_header(const char *path) {',
           '  if (strncmp(path,"/usr/include/",13)) return nullptr;',
           '  path += 13;']
    for h in sorted((sdk/'include').rglob('*.h')):
        name=h.relative_to(sdk/'include').as_posix()
        lines.append('  if (!strcmp(path,%s)) return %s;'%(json.dumps(name),json.dumps(h.read_text())))
    lines+=['  return nullptr;','}']
    put(out/'libcpp/guest-headers.h','\n'.join(lines))

def patch_files(text):
    text=text.replace('static bool open_file (_cpp_file *file);','#include "guest-headers.h"\nstatic bool open_file (_cpp_file *file);')
    text=text.replace('  file->err_no = errno;\n\n  return false;', '''  if (errno == ENOENT || errno == ENOTDIR || errno == 0)
    if (const char *data = guest_header (file->path))
      {
        file->fd = -1;
        file->st.st_mode = S_IFREG | 0444;
        file->st.st_size = strlen (data);
        file->err_no = 0;
        return true;
      }
  file->err_no = errno;
  return false;''',1)
    return text.replace('  while ((count = read (file->fd, buf + total, size - total)) > 0)', '''  if (file->fd == -1 && guest_header (file->path))
    {
      memcpy (buf, guest_header (file->path), size);
      total = size;
      count = 0;
    }
  else while ((count = read (file->fd, buf + total, size - total)) > 0)''',1)
