#include <crails/image.hpp>
#include <Magick++.h>
#include <cassert>
#include <filesystem>
#include <iostream>

using namespace std;
using namespace Crails;

// The former name remains valid
static_assert(is_same_v<BasicImage, Image::Basic>);

static const filesystem::path storage = filesystem::temp_directory_path() / "crails-image-test";

class TestImage : public Image::Basic
{
public:
  TestImage(const string& uid) : Image::Basic(uid) {}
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

  // Resized and cropped copies are new files
  TestImage original = make("original", 400, 200, "jpg");
  assert(original.size() == (pair<size_t, size_t>{400, 200}));
  for (const BasicImage& copy : {original.resized(100, 100, BasicImage::PreserveAspectRatio),
                                 original.cropped(100, 100, BasicImage::PreserveAspectRatio)})
  {
    assert(copy.get_name() != original.get_name());
    const TestImage stored(copy);
    assert(stored.size().first <= 100 && stored.size().second <= 100);
    TestImage(copy).cleanup_files();
  }
  original.cleanup_files();

  TestImage vector_image("drawing.image/svg+xml.svg");

  // Metadata is removed from the file itself, once rotated as it said
  for (const string extension : {"jpg", "png", "webp"})
  {
    TestImage photo("photo_" + extension + ".image/" + extension + '.' + extension);
    Magick::Image picture(Magick::Geometry(80, 60), Magick::Color("blue"));

    picture.attribute("comment", "somewhere");
    picture.write(photo.get_filepath());
    assert(photo.strip_metadata());
    Magick::Image stripped(photo.get_filepath());
    assert(stripped.columns() == 80 && stripped.attribute("comment").empty());
    photo.cleanup_files();
  }
  assert(!vector_image.strip_metadata());

  // Rotated a quarter turn, according to EXIF data of 26 bytes
  static const char exif[] = "Exif\0\0MM\0*\0\0\0\10\0\1\1\22\0\3\0\0\0\1\0\6\0\0\0\0\0\0";
  for (const string extension : {"jpg", "webp"})
  {
    TestImage photo("turned_" + extension + ".image/" + extension + '.' + extension);
    Magick::Image picture(Magick::Geometry(80, 60), Magick::Color("blue"));

    // Writing the orientation too: ImageMagick overwrites the tag of the profile with it
    picture.orientation(Magick::RightTopOrientation);
    picture.profile("exif", Magick::Blob(exif, sizeof(exif) - 1));
    picture.write(photo.get_filepath());
    assert(photo.strip_metadata());
    Magick::Image stripped(photo.get_filepath());
    assert(stripped.columns() == 60 && stripped.rows() == 80);
    photo.cleanup_files();
  }

  assert(count_files() == 0);
  filesystem::remove_all(storage);
  cout << "OK" << endl;
  return 0;
}
