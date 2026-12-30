#ifndef  CRAILS_IMAGE_HPP
# define CRAILS_IMAGE_HPP

# include <crails/attachment.hpp>
# include <cstddef>
# include <utility>

namespace Crails
{
  namespace Image
  {
    class Basic : public Attachment
    {
    public:
      enum Option
      {
        NoOption = 0,
        PreserveAspectRatio
      };

      Basic()
      {
      }

      Basic(const std::string& uid) : Attachment(uid)
      {
      }

      virtual unsigned short get_default_image_quality() const
      {
        return 85;
      }

      bool strip_metadata() const;

      std::pair<std::size_t, std::size_t> size() const;
      Basic resized(unsigned int x, unsigned int y, int options = NoOption);
      Basic cropped(unsigned int max_x, unsigned int max_y, int options = NoOption);
    };
  }

  typedef Image::Basic BasicImage;
}

#endif
