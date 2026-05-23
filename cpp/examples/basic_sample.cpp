#include "cppwebdriver/webdriver.hpp"

#include <iostream>

int main()
{
    try {
        cppwebdriver::WebDriverConfig config;
        config.browser.browser = cppwebdriver::Browser::Firefox;
        config.browser.headless = true;
        config.debug.enabled = true;
        config.debug.dump_http = true;

        cppwebdriver::WebDriver driver(config);
        driver.get("https://example.com/");

        std::cout << "URL: " << driver.current_url() << "\n";
        std::cout << "Title: " << driver.title() << "\n";

        auto heading = driver.find_element(cppwebdriver::By::css_selector("h1"));
        std::cout << "H1: " << heading.text() << "\n";

        driver.quit();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
