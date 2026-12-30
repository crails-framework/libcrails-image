#include "image.hpp"
#include "image/orientation.hpp"
#include "image/still.hpp"
#include <filesystem>

using namespace Crails;
using namespace Crails::Image;
using namespace std;

pair<size_t, size_t> Basic::size() const
{
  Magick::Image image(get_filepath());

  return {image.columns(), image.rows()};
}

Basic Basic::resized(unsigned int width, unsigned int height, int options)
{
  Magick::Image    image(get_filepath());
  Magick::Geometry size(width, height);
  Basic       copy(*this);

  copy.new_uid();
  size.aspect(options & PreserveAspectRatio);
  image.quality(get_default_image_quality());
  image.resize(size);
  image.magick(extension);
  image.write(get_store_path() + '/' + copy.get_filename());
  return copy;
}

static void get_geometry_for_crop_preserving_aspect_ratio(unsigned int width, unsigned int height, unsigned int& max_x, unsigned int& max_y)
{   
  float width_ratio, height_ratio, resize_ratio;
  float long_side_max  = std::max(max_x, max_y);
  float short_side_max = std::min(max_x, max_y);

  if (width > height)
  { 
    width_ratio  = long_side_max / width;
    height_ratio = short_side_max / height;
  }
  else
  { 
    width_ratio  = short_side_max / height;
    height_ratio = long_side_max / width;
  } 
  resize_ratio = std::min(width_ratio, height_ratio);
  max_x        = height * resize_ratio;
  max_y        = width  * resize_ratio;
}

Basic Basic::cropped(unsigned int max_x, unsigned max_y, int options)
{
  Magick::Image image(get_filepath());
  Basic    copy(*this);

  copy.new_uid();
  if (image.columns() > max_x || image.rows() > max_y)
  {
    if (options & PreserveAspectRatio)
      get_geometry_for_crop_preserving_aspect_ratio(image.columns(), image.rows(), max_x, max_y);
    image.zoom(Magick::Geometry(max_x, max_y));
  }
  image.quality(get_default_image_quality());
  image.magick(extension);
  image.write(get_store_path() + '/' + copy.get_filename());
  return copy;
}

// Like autoOrient, which only knows the orientation of some formats
static void apply_orientation(Magick::Image& image, const string& path, const string& decoder)
{
  if (image.orientation() == Magick::UndefinedOrientation && (decoder == "png" || decoder == "webp"))
  {
    const Magick::Blob profile = image.profile("exif");
    string exif(static_cast<const char*>(profile.data()), profile.length());

    if (exif.empty() && decoder == "png")
      exif = png_exif_chunk(path);
    if (const unsigned int orientation = orientation_in_exif(exif))
      image.orientation(static_cast<Magick::OrientationType>(orientation));
  }
  image.autoOrient();
}

bool Basic::strip_metadata() const
{
  const string path = get_filepath();
  const string temporary = path + ".tmp";
  vector<Magick::Image> frames;

  if (!read_still_image(path, extension, frames))
    return false;

  Magick::Image& image = frames.front(); // keeps the quality it was saved with

  apply_orientation(image, path, decoder_for(extension));
  strip_but_color_profile(image, true);
  image.write(decoder_for(extension) + ':' + temporary);
  filesystem::rename(temporary, path);
  return true;
}
