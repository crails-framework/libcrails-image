#include "orientation.hpp"
#include <algorithm>
#include <cstdint>
#include <fstream>

using namespace std;

static uint32_t read_number(const string_view data, size_t at, size_t bytes, bool big_endian)
{
  uint32_t value = 0;

  if (at + bytes > data.size())
    return 0;
  for (size_t i = 0 ; i < bytes ; ++i)
    value = (value << 8) | static_cast<unsigned char>(data[at + (big_endian ? i : bytes - 1 - i)]);
  return value;
}

unsigned int Crails::Image::orientation_in_exif(string_view data)
{
  if (data.substr(0, 4) == "Exif")
    data.remove_prefix(min<size_t>(6, data.size()));

  const bool big_endian = data.substr(0, 2) == "MM";
  const size_t directory = read_number(data, 4, 4, big_endian);
  const unsigned int count = read_number(data, directory, 2, big_endian);

  for (unsigned int i = 0 ; i < count ; ++i)
  {
    const size_t entry = directory + 2 + i * 12;

    if (read_number(data, entry, 2, big_endian) == 0x0112)
    {
      const unsigned int value = read_number(data, entry + 8, 2, big_endian);

      return value <= 8 ? value : 0;
    }
  }
  return 0;
}

string Crails::Image::png_exif_chunk(const string& path)
{
  ifstream file(path, ios::binary);
  const string data((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());

  for (size_t at = 8 ; at + 8 <= data.size() ;)
  {
    const size_t length = read_number(data, at, 4, true);

    if (data.compare(at + 4, 4, "eXIf") == 0)
      return data.substr(at + 8, length);
    at += length + 12;
  }
  return string();
}
