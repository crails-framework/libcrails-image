#include <crails/image/orientation.hpp>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace std;
using namespace Crails::Image;

int main()
{
  static const char big[] = "Exif\0\0MM\0*\0\0\0\10\0\1\1\22\0\3\0\0\0\1\0\6\0\0\0\0\0\0";
  static const char little[] = "II*\0\10\0\0\0\1\0\22\1\3\0\1\0\0\0\10\0\0\0\0\0\0\0";
  const string exif(big, sizeof(big) - 1);

  assert(orientation_in_exif(exif) == 6);
  assert(orientation_in_exif(exif.substr(6)) == 6);
  assert(orientation_in_exif(string_view(little, sizeof(little) - 1)) == 8);
  // Truncated or unrelated data
  for (size_t length = 0 ; length < 24 ; ++length)
    assert(orientation_in_exif(string_view(exif).substr(0, length)) == 0);
  assert(orientation_in_exif("not exif data at all") == 0);

  const string path = (filesystem::temp_directory_path() / "crails-orientation.png").string();
  const string data = exif.substr(6);

  {
    ofstream file(path, ios::binary);

    file << "\x89PNG\r\n\x1a\n" << string("\0\0\0\1", 4) << "tEXtaCRC!"
         << string("\0\0\0", 3) << static_cast<char>(data.size()) << "eXIf" << data << "CRC!";
  }
  assert(png_exif_chunk(path) == data);
  assert(png_exif_chunk(path + ".missing").empty());
  filesystem::remove(path);

  cout << "OK" << endl;
  return 0;
}
