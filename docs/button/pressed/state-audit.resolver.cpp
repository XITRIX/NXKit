// Read-only source snapshot for state-audit.py; not built into NXKit.
UIButtonConfiguration UIButton::resolvedConfiguration(const UIButtonConfiguration& original)const{
    auto c=original;auto kind=canonical(c.factoryStyle());
#if defined(PLATFORM_DESKTOP) && defined(__APPLE__) && !defined(PLATFORM_IOS)
    // The portable Mac host uses the supported macOS backend as its Mac idiom.
    switch(c.macIdiomStyle()){case UIButtonConfigurationMacIdiomStyle::bordered:kind=Factory::gray;break;case UIButtonConfigurationMacIdiomStyle::borderless:kind=Factory::plain;break;case UIButtonConfigurationMacIdiomStyle::borderlessTinted:kind=Factory::tinted;break;default:break;}
#endif
    const auto traits=traitCollection();const bool dark=traits&&traits->userInterfaceStyle()==UIUserInterfaceStyle::dark;
    const auto tint=tintColor().resolvedColorWithTraitCollection(traits);auto background=c.baseBackgroundColor().value_or(tint).resolvedColorWithTraitCollection(traits);
    auto fg=c.baseForegroundColor().value_or(kind==Factory::gray||c.isGlass()?UIColor::label:kind==Factory::filled?UIColor::white:tint).resolvedColorWithTraitCollection(traits);
    if((kind==Factory::prominentGlass||(kind==Factory::glass&&isSelected()))&&!c.baseForegroundColor())fg=UIColor::white;
    const bool selected=isSelected()&&c.automaticallyUpdateForSelection();UIColor fill=UIColor::clear;
    if(kind==Factory::gray)fill=c.baseBackgroundColor().value_or(UIColor::secondarySystemFill).resolvedColorWithTraitCollection(traits);
    if(kind==Factory::tinted)fill=colorAlpha(background,dark?.25f:.18f);
    if(kind==Factory::filled)fill=background;
    if(kind==Factory::glass&&isSelected())fill=background;
    if(selected&&(kind==Factory::plain||kind==Factory::gray)){fill=colorAlpha(background,dark?.25f:.18f);fg=c.baseForegroundColor().value_or(tint).resolvedColorWithTraitCollection(traits);}
    if(selected&&kind==Factory::tinted){fill=background;fg=c.baseForegroundColor().value_or(UIColor::white).resolvedColorWithTraitCollection(traits);}
    if(!isEnabled()){
        fg=UIColor::tertiaryLabel.resolvedColorWithTraitCollection(traits);
        if(kind==Factory::gray&&c.baseBackgroundColor())fill=colorAlpha(background,.75f);
        else if(kind==Factory::gray||kind==Factory::tinted||kind==Factory::filled)fill=UIColor::tertiarySystemFill.resolvedColorWithTraitCollection(traits);
    }else if(isHighlighted()){
        if(dark){if(kind==Factory::plain||kind==Factory::gray)fg=whiteOverlay(fg,.2f);else if(kind==Factory::tinted||(c.isGlass()&&kind!=Factory::prominentGlass))fg=whiteOverlay(fg,.1f);else if(kind!=Factory::prominentGlass)fg=colorAlpha(fg,.75f);
            if(kind==Factory::gray)fill=c.baseBackgroundColor()?colorAlpha(fill,.75f):whiteOverlay(fill,.05f);else if(kind==Factory::tinted)fill=colorAlpha(fill,.7f);else if(kind==Factory::filled)fill=whiteOverlay(fill,.2f);
        }else {if(kind!=Factory::prominentGlass)fg=colorAlpha(fg,.75f);if(kind==Factory::gray||kind==Factory::filled)fill=colorAlpha(fill,.75f);else if(kind==Factory::tinted)fill=colorAlpha(fill,.65f);}
    }
    c._resolvedForegroundColor=fg;if(!c.background().hasCustomBackgroundColor())c.background().setResolvedBackgroundColor(fill);return c;
}
