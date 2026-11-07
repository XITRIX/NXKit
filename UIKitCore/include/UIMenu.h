#pragma once
#include <UIMenuElement.h>
#include <stdexcept>
#include <vector>
namespace NXKit {
using UIMenuIdentifier=std::string;
enum class UIMenuOptions:std::uint32_t { none=0,displayInline=1,destructive=2,singleSelection=1<<5 };
constexpr UIMenuOptions operator|(UIMenuOptions a,UIMenuOptions b){return UIMenuOptions(std::uint32_t(a)|std::uint32_t(b));}
constexpr UIMenuOptions operator&(UIMenuOptions a,UIMenuOptions b){return UIMenuOptions(std::uint32_t(a)&std::uint32_t(b));}
enum class UIMenuElementSize { automatic=-1,small=0,medium=1,large=2 };
/** Portable immutable menu hierarchy. Presentation belongs to a component kit. */
class UIMenu:public UIMenuElement {
public:
    UIMenu(std::string title,std::vector<std::shared_ptr<UIMenuElement>> children,
           UIMenuOptions options=UIMenuOptions::none,UIMenuIdentifier identifier={},std::shared_ptr<UIImage> image=nullptr)
        :UIMenuElement(std::move(title)),_identifier(std::move(identifier)),_options(options),_children(std::move(children)) {
        for(const auto& child:_children)if(!child)throw std::invalid_argument("Menu child must not be null");
        setImage(std::move(image));
    }
    static std::shared_ptr<UIMenu> menuWithTitle(std::string title,std::vector<std::shared_ptr<UIMenuElement>> children){return std::make_shared<UIMenu>(std::move(title),std::move(children));}
    const UIMenuIdentifier& identifier() const{return _identifier;}
    UIMenuOptions options() const{return _options;}
    const std::vector<std::shared_ptr<UIMenuElement>>& children() const{return _children;}
    std::shared_ptr<UIMenu> menuByReplacingChildren(std::vector<std::shared_ptr<UIMenuElement>> children) const {
        auto result=std::make_shared<UIMenu>(title(),std::move(children),_options,_identifier,image());result->_size=_size;return result;
    }
    UIMenuElementSize preferredElementSize() const{return _size;}
    void setPreferredElementSize(UIMenuElementSize size){if(int(size)<-1||int(size)>2)throw std::invalid_argument("Invalid menu size");_size=size;}
private:
    UIMenuIdentifier _identifier;
    UIMenuOptions _options;
    std::vector<std::shared_ptr<UIMenuElement>> _children;
    UIMenuElementSize _size=UIMenuElementSize::automatic;
};
}
