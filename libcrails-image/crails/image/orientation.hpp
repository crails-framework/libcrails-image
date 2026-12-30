#ifndef  CRAILS_IMAGE_ORIENTATION_HPP
# define CRAILS_IMAGE_ORIENTATION_HPP

# include <string>
# include <string_view>

namespace Crails::Image
{
  unsigned int orientation_in_exif(std::string_view); // from 1 to 8, 0 if none
  std::string png_exif_chunk(const std::string& path);
}

#endif
