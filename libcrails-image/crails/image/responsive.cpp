#include "responsive.hpp"
#include "still.hpp"
#include <crails/media_description.hpp>
#include <crails/logger.hpp>
#include <algorithm>
#include <filesystem>

using namespace Crails;
using namespace Crails::Image;
using namespace std;

const vector<unsigned int> Responsive::default_variant_widths{320, 640, 960, 1280, 1920};

bool Responsive::prepare_variants(const vector<unsigned int>& widths)
{
  if (!strip_metadata())
    return false;

  Magick::Image header;
  MediaDescription description;
  vector<string> selected;

  header.ping(decoder_for(extension) + ':' + get_filepath());
  for (unsigned int width : MediaDescription::select_sizes(widths, header.columns()))
    selected.push_back(to_string(width));
  if (selected.empty())
    return false;
  description.width = header.columns();
  description.height = header.rows();
  description.lists = {selected};
  set_suffix(description.to_string()); // for instance: 4032x3024~320-640-960-1280-1920
  create_variant_placeholders();
  return true;
}

pair<unsigned int, unsigned int> Responsive::get_dimensions() const
{
  const auto description = MediaDescription::parse(get_suffix());

  return {description.width, description.height};
}

vector<Responsive::Variant> Responsive::get_variants() const
{
  const auto description = MediaDescription::parse(get_suffix());
  vector<Variant> variants;

  for (const unsigned int width : description.numbers(0))
  {
    const auto height = (static_cast<unsigned long long>(description.height) * width + description.width / 2) / description.width;

    variants.push_back({width, max(1u, static_cast<unsigned int>(height))});
  }
  return variants;
}

static string variant_filename(const Responsive::Variant& variant)
{
  return 'w' + to_string(variant.width) + ".webp";
}

string Responsive::get_variant_filepath(const Variant& variant) const
{
  return get_derived_filepath(variant_filename(variant));
}

string Responsive::get_variant_url(const Variant& variant) const
{
  return get_derived_url(variant_filename(variant));
}

void Responsive::create_variant_placeholders() const
{
  for (const Variant& variant : get_variants())
  {
    error_code error;

    filesystem::create_hard_link(get_filepath(), get_variant_filepath(variant), error);
    if (error)
      logger << Logger::Error << "cannot link " << get_variant_filepath(variant) << ": " << error.message() << Logger::endl;
  }
}

bool Responsive::generate_variants() const
{
  const auto variants = get_variants();
  vector<Magick::Image> frames;

  if (variants.empty() || !read_still_image(get_filepath(), extension, frames))
    return false;

  Magick::Image& image = frames.front();
  const bool cmyk = image.colorSpace() == Magick::CMYKColorspace;

  if (cmyk)
    image.colorSpace(Magick::sRGBColorspace);
  strip_but_color_profile(image, !cmyk);
  image.quality(get_default_image_quality());
  image.magick("WEBP");

  for (const Variant& variant : variants)
  {
    const string path = get_variant_filepath(variant);
    Magick::Image copy(image);

    if (variant.width != image.columns())
    {
      Magick::Geometry geometry(variant.width, variant.height);

      geometry.aspect(true); // exactly these dimensions
      copy.resize(geometry);
    }
    // The placeholder is a link to the original: replace it, never write into it
    copy.write("webp:" + path + ".tmp");
    filesystem::rename(path + ".tmp", path);
  }
  // It may have been deleted while we were working
  if (!filesystem::exists(get_filepath()))
    remove_derived_files();
  return true;
}

string Responsive::srcset() const
{
  string sources;

  for (const Variant& variant : get_variants())
  {
    if (!sources.empty())
      sources += ", ";
    sources += get_variant_url(variant) + ' ' + to_string(variant.width) + 'w';
  }
  return sources;
}
