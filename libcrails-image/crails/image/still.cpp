#include "still.hpp"
#include <algorithm>

using namespace std;

// The decoder follows the extension: ImageMagick must not guess it from an uploaded file
string Crails::Image::decoder_for(string extension)
{
  transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
  if (extension == "jpg" || extension == "jpeg")
    return "jpeg";
  if (extension == "png" || extension == "webp" || extension == "gif")
    return extension;
  if (extension == "tif" || extension == "tiff")
    return "tiff";
  return string();
}

// Refuses what has several frames or too many pixels to be decoded safely
bool Crails::Image::read_still_image(const string& path, const string& extension, vector<Magick::Image>& frames)
{
  static const size_t max_pixels = 100'000'000;
  const string decoder = decoder_for(extension);
  Magick::Image header;

  if (decoder.empty())
    return false;
  header.ping(decoder + ':' + path);
  if (header.columns() * header.rows() > max_pixels)
    return false;
  Magick::readImages(&frames, decoder + ':' + path);
  return frames.size() == 1;
}

// Without its color profile, a picture could change colors
void Crails::Image::strip_but_color_profile(Magick::Image& image, bool keep_profile)
{
  const Magick::Blob color_profile = image.iccColorProfile();

  image.strip();
  if (keep_profile && color_profile.length() > 0)
    image.iccColorProfile(color_profile);
}
