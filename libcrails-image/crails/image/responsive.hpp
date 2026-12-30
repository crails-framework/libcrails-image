#ifndef  CRAILS_IMAGE_RESPONSIVE_HPP
# define CRAILS_IMAGE_RESPONSIVE_HPP

# include "../image.hpp"
# include <vector>

namespace Crails::Image
{
  class Responsive : public Basic
  {
  public:
    struct Variant
    {
      unsigned int width, height;
    };

    static const std::vector<unsigned int> default_variant_widths;

    Responsive()
    {
    }

    Responsive(const std::string& uid) : Basic(uid)
    {
    }

    std::pair<unsigned int, unsigned int> get_dimensions() const; // {0, 0} if unknown
    std::vector<Variant> get_variants() const; // empty if not prepared
    std::string get_variant_filepath(const Variant&) const;
    std::string get_variant_url(const Variant&) const;

    bool prepare_variants(const std::vector<unsigned int>& widths = default_variant_widths);
    bool generate_variants() const;

    std::string srcset() const;

  protected:
    void after_link() override { create_variant_placeholders(); }
  private:
    void create_variant_placeholders() const;
  };
}

#endif
