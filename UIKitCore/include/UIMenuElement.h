#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
namespace NXKit {
class UIImage;
enum class UIMenuElementAttributes:std::uint32_t { none=0,disabled=1,destructive=2,hidden=4,keepsMenuPresented=8 };
constexpr UIMenuElementAttributes operator|(UIMenuElementAttributes a,UIMenuElementAttributes b){return UIMenuElementAttributes(std::uint32_t(a)|std::uint32_t(b));}
constexpr UIMenuElementAttributes operator&(UIMenuElementAttributes a,UIMenuElementAttributes b){return UIMenuElementAttributes(std::uint32_t(a)&std::uint32_t(b));}
enum class UIMenuElementState { off,on,mixed };
class UIMenuElement {
public:
    virtual ~UIMenuElement()=default;
    const std::string& title() const{return _title;}
    void setTitle(std::string title){_title=std::move(title);}
    std::shared_ptr<UIImage> image() const{return _image;}
    void setImage(std::shared_ptr<UIImage> image){_image=std::move(image);}
protected:
    explicit UIMenuElement(std::string title={}):_title(std::move(title)){}
private:
    std::string _title;
    std::shared_ptr<UIImage> _image;
};
}
