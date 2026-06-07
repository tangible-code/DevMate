var title = document.getElementById("title");
var title_div = document.querySelector(".cover_title");

title.addEventListener('input', ()=>
{
    title_div.innerHTML = title.value;
});

var about = document.getElementById("about");
var about_div = document.querySelector(".cover_about");

about.addEventListener('input', ()=>
{
    about_div.innerHTML = about.value;
});


var description = document.getElementById("description");
var description_div = document.querySelector(".cover_body");

description.addEventListener('input', ()=>
{
    description_div.innerHTML = description.value;
});