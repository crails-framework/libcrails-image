#include <crails/image/responsive.hpp>
#include <Magick++.h>
#include <cassert>
#include <filesystem>
#include <iostream>

using namespace std;
using namespace Crails;

static const filesystem::path storage = filesystem::temp_directory_path() / "crails-responsive-image-test";

class TestImage : public Image::Responsive
{
public:
  TestImage(const string& uid) : Image::Responsive(uid) {}
  string get_store_path() const override { return storage.string(); }
  string get_url() const override { return "/attachments/" + get_filename(); }
};

static TestImage make(const string& name, unsigned int width, unsigned int height, const string& extension)
{
  TestImage image(name + ".image/" + extension + '.' + extension);
  Magick::Image picture(Magick::Geometry(width, height), Magick::Color("red"));

  picture.write(image.get_filepath());
  return image;
}

static size_t count_files()
{
  return distance(filesystem::directory_iterator(storage), filesystem::directory_iterator());
}

int main()
{
  Magick::InitializeMagick(nullptr);
  filesystem::remove_all(storage);
  filesystem::create_directories(storage);

  TestImage large = make("large", 2400, 1350, "jpg");

  assert(large.get_variants().empty());
  assert(large.prepare_variants());
  assert(large == "large~2400x1350~320-640-960-1280-1920.image/jpg.jpg");
  assert(TestImage(large).get_dimensions() == (pair<unsigned int, unsigned int>{2400, 1350}));

  const auto variants = large.get_variants();

  assert(variants.size() == 5); // 320, 640, 960, 1280, 1920
  assert(variants.front().width == 320 && variants.front().height == 180);
  assert(large.get_variant_url(variants.front()) == "/attachments/large~2400x1350~320-640-960-1280-1920~w320.webp");

  // Until generated, they are the original
  for (const auto& variant : variants)
    assert(filesystem::equivalent(large.get_variant_filepath(variant), large.get_filepath()));

  assert(large.srcset().find("~w320.webp 320w, /attachments/") != string::npos);
  assert(TestImage("unprepared.image/jpg.jpg").srcset().empty());

  const auto original_size = filesystem::file_size(large.get_filepath());

  assert(large.generate_variants());
  for (const auto& variant : variants)
  {
    Magick::Image picture(large.get_variant_filepath(variant));
    assert(picture.columns() == variant.width && picture.rows() == variant.height);
  }
  assert(filesystem::file_size(large.get_filepath()) == original_size);

  // Never upscaled
  TestImage small = make("small", 100, 50, "png");
  assert(small.prepare_variants() && small.generate_variants());
  assert(small.get_variants().size() == 1 && small.get_variants().front().width == 100);

  // Custom widths, kept in the name
  TestImage custom = make("custom", 1000, 500, "jpg");
  assert(custom.prepare_variants({800, 400, 1600, 400}));
  assert(custom == "custom~1000x500~400-800-1000.image/jpg.jpg");
  const auto chosen = TestImage(custom).get_variants();
  assert(chosen.size() == 3 && chosen[1].width == 800 && chosen[1].height == 400);

  // Renaming takes the variants along, and never overwrites
  const size_t files = count_files();
  custom.use_name("renamed");
  assert(custom == "renamed~1000x500~400-800-1000.image/jpg.jpg");
  assert(count_files() == files);
  for (const auto& variant : custom.get_variants())
    assert(filesystem::exists(custom.get_variant_filepath(variant)));
  for (const string refused : {"large", "small", "a/b", "a~b", ""})
  {
    bool thrown = false;
    try { custom.use_name(refused); }
    catch (const exception&) { thrown = true; }
    assert(thrown);
  }
  // Deleted through the base class, as the CMS does
  Attachment& plain = custom;
  plain.Attachment::cleanup_files();
  assert(count_files() == files - 4);

  // Formats without variants
  TestImage vector_image("drawing.image/svg+xml.svg");
  assert(!vector_image.prepare_variants());

  // A linked image gets placeholders of its own
  TestImage linked("linked~100x50~100.image/png.png");
  linked.link_to(small);
  assert(filesystem::equivalent(linked.get_variant_filepath(linked.get_variants().front()), small.get_filepath()));
  linked.cleanup_files();

  // Variants are deleted with their attachment, and with it only
  large.cleanup_files();
  assert(small.get_variants().size() == 1);
  small.cleanup_files();
  assert(count_files() == 0);

  filesystem::remove_all(storage);
  cout << "OK" << endl;
  return 0;
}
