#ifndef  CRAILS_IMAGE_STILL_HPP
# define CRAILS_IMAGE_STILL_HPP

# include <Magick++.h>
# include <string>
# include <vector>

namespace Crails::Image
{
  std::string decoder_for(std::string extension);
  bool read_still_image(const std::string& path, const std::string& extension, std::vector<Magick::Image>& frames);
  void strip_but_color_profile(Magick::Image&, bool keep_profile);
}

#endif
